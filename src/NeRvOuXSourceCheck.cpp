//
// This file is part of the aMule Project.
//
// Copyright (c) 2003-2026 aMule Team ( https://amule-org.github.io )
//
// Any parts of this program derived from the xMule, lMule or eMule project,
// or contributed by third-party developers are copyrighted by their
// respective authors.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301, USA
//

#include "NeRvOuXSourceCheck.h"

#include <protocol/Protocols.h>
#include <protocol/ed2k/Client2Server/TCP.h>
#include <protocol/ed2k/Client2Server/UDP.h>

#include "amule.h"
#include "GetTickCount.h"
#include "GlobalSourceQueue.h" // Needed for AwaitsFirstServerStatus
#include "IPFilter.h"
#include "MD4Hash.h"
#include "MemFile.h"
#include "OtherFunctions.h"
#include "Packet.h"
#include "Preferences.h"
#include "Server.h"
#include "ServerConnect.h"
#include "ServerList.h"
#include "ServerSourceRecords.h"
#include "Statistics.h"
#include "kademlia/kademlia/Kademlia.h"
#include "kademlia/kademlia/Search.h"
#include "kademlia/kademlia/SearchManager.h"
#include "kademlia/utils/UInt128.h"

namespace
{

// Every check is a datagram to each server, and servers ignore who asks too much.
const std::size_t MAX_RUNNING = 5;
const uint64 SERVER_ANSWER_MS = 10 * 1000;
const uint64 REUSE_MS = 60 * 1000;
const uint64 FORGET_MS = 30 * 60 * 1000;

std::map<CMD4Hash, NeRvOuXSourceCheck::Check> s_checks;

void WriteRequest(CMemFile &data, const CMD4Hash &hash, uint64 size, bool withSize)
{
	data.WriteHash(hash);
	if (withSize) {
		if (size > OLD_MAX_FILE_SIZE) {
			data.WriteUInt32(0);
			data.WriteUInt64(size);
		} else {
			data.WriteUInt32(static_cast<uint32>(size));
		}
	}
}

uint32 AskServers(const CMD4Hash &hash, uint64 size)
{
	if (!theApp->IsConnectedED2K()) {
		return 0;
	}
	const bool large = size > OLD_MAX_FILE_SIZE;
	const CServer *current = theApp->serverconnect->GetCurrentServer();
	uint32 asked = 0;

	if (current && (!large || current->SupportsLargeFilesTCP())) {
		CMemFile data(28);
		WriteRequest(data, hash, size, true);
		CPacket *packet = new CPacket(data, OP_EDONKEYPROT, OP_GETSOURCES);
		theStats::AddUpOverheadServer(packet->GetPacketSize());
		theApp->serverconnect->SendPacket(packet, true);
		++asked;
	}

	for (const CServer *listed : theApp->serverlist->CopySnapshot()) {
		if (current && listed->GetAddress() == current->GetAddress() &&
			listed->GetPort() == current->GetPort()) {
			continue;
		}
		CServer *server =
			theApp->serverlist->GetServerByAddress(listed->GetAddress(), listed->GetPort());
		if (!server || (large && !server->SupportsLargeFilesUDP()) ||
			AwaitsFirstServerStatus(server->IsUDPStatusKnown(),
				server->GetLastPingedTime(),
				server->GetRealLastPingedTime(),
				time(nullptr))) {
			continue;
		}
		const bool withSize = (server->GetUDPFlags() & SRV_UDPFLG_EXT_GETSOURCES2) != 0;
		CMemFile data(28);
		WriteRequest(data, hash, size, withSize);
		CPacket packet(data, OP_EDONKEYPROT, withSize ? OP_GLOBGETSOURCES2 : OP_GLOBGETSOURCES);
		theStats::AddUpOverheadServer(packet.GetPacketSize());
		theApp->serverconnect->SendUDPPacket(&packet, server, false);
		++asked;
	}
	return asked;
}

// 0 when a download or an earlier check is already looking for the file.
uint32 AskKad(const CMD4Hash &hash)
{
	if (!theApp->IsConnectedKad()) {
		return 0;
	}
	const Kademlia::CSearch *search = Kademlia::CSearchManager::PrepareLookup(
		Kademlia::CSearch::FILE, true, Kademlia::CUInt128(hash.GetHash()));
	return search ? search->GetSearchID() : 0;
}

// `ip` as an eD2k HighID.
bool IsUsable(uint32 ip, uint16 port)
{
	const bool own =
		port == thePrefs::GetPort() && (ip == theApp->GetED2KID() || ip == theApp->GetPublicIP());
	return !own && port != 0 && IsGoodIP(ip, thePrefs::FilterLanIPs()) &&
	       !theApp->ipfilter->IsFiltered(ip);
}

} // namespace

namespace NeRvOuXSourceCheck
{

EStart Start(const CMD4Hash &hash, std::uint64_t size)
{
	const uint64 now = ::GetTickCount64();
	std::size_t running = 0;
	for (auto it = s_checks.begin(); it != s_checks.end();) {
		if (IsRunning(it->second)) {
			++running;
		} else if (now - it->second.startedAt > FORGET_MS) {
			it = s_checks.erase(it);
			continue;
		}
		++it;
	}

	const auto known = s_checks.find(hash);
	if (known != s_checks.end() &&
		(IsRunning(known->second) || now - known->second.startedAt < REUSE_MS)) {
		return EStart::Running;
	}
	if (!theApp->IsConnectedED2K() && !theApp->IsConnectedKad()) {
		return EStart::Offline;
	}
	if (running >= MAX_RUNNING) {
		return EStart::Busy;
	}

	// In the list before asking: the Kad search reads the size from here.
	Check &check = s_checks[hash];
	check = Check();
	check.size = size;
	check.startedAt = now;
	check.asked = AskServers(hash, size);
	check.kadSearchID = AskKad(hash);
	return EStart::Started;
}

const Check *Find(const CMD4Hash &hash)
{
	const auto it = s_checks.find(hash);
	return it != s_checks.end() ? &it->second : nullptr;
}

bool IsRunning(const Check &check)
{
	return (check.asked != 0 && ::GetTickCount64() - check.startedAt < SERVER_ANSWER_MS) ||
	       (check.kadSearchID != 0 && Kademlia::CSearchManager::IsSearching(check.kadSearchID));
}

void OnServerSources(const CMD4Hash &hash,
	const CMemFile &packet,
	std::uint32_t serverIP,
	std::uint16_t serverPort,
	bool obfuscated,
	bool weAdvertisedIPv6)
{
	const auto it = s_checks.find(hash);
	if (it == s_checks.end() || packet.GetAvailable() < 1) {
		return;
	}
	CNeRvOuXSourceTally &tally = it->second.tally;
	const CNeRvOuXSourceTally::Address server(serverIP, serverPort);
	const uint8 *data = packet.GetRawBuffer() + packet.GetPosition();
	std::size_t left = static_cast<std::size_t>(packet.GetAvailable()) - 1;
	uint8 count = *data++;

	tally.AddAnswer(server);
	uint32 lowIds = 0;
	for (; count != 0; --count) {
		const SServerSourceRecordParse parsed =
			ParseServerSourceRecord(data, left, obfuscated, weAdvertisedIPv6);
		if (!parsed.ok) {
			break;
		}
		data += parsed.bytesConsumed;
		left -= parsed.bytesConsumed;
		if (parsed.record.isIPv6) {
			continue;
		}
		const uint32 id = parsed.record.userid;
		if (!::IsLowID(id)) {
			if (IsUsable(id, parsed.record.port)) {
				tally.AddDirect({ id, parsed.record.port });
			}
		} else if (id != 0) {
			const CServer *current = theApp->serverconnect->GetCurrentServer();
			const bool own = id == theApp->GetED2KID() && current &&
					 current->GetIP() == serverIP && current->GetPort() == serverPort;
			lowIds += own ? 0 : 1;
		}
	}
	tally.SetLowIds(server, lowIds);
}

void OnKadSource(std::uint32_t searchID, std::uint8_t type, std::uint32_t ip, std::uint16_t tcpPort)
{
	for (auto &entry : s_checks) {
		if (entry.second.kadSearchID != searchID) {
			continue;
		}
		const uint32 id = wxUINT32_SWAP_ALWAYS(ip);
		if (IsUsable(id, tcpPort)) {
			// 1 and 4 accept connections; 3, 5 and 6 are called through a buddy or over UDP.
			if (type == 1 || type == 4) {
				entry.second.tally.AddDirect({ id, tcpPort });
			} else if (type == 3 || type == 5 || type == 6) {
				entry.second.tally.AddKadCallback({ id, tcpPort });
			}
		}
		return;
	}
}

std::uint64_t GetSize(const CMD4Hash &hash)
{
	const Check *check = Find(hash);
	return check ? check->size : 0;
}

} // namespace NeRvOuXSourceCheck
