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

#ifndef NERVOUXSOURCECHECK_H
#define NERVOUXSOURCECHECK_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>

class CMD4Hash;
class CMemFile;

// NeRvOuX: who has a file right now, asked before downloading it.
//
// The source count of a search result is what a server or a Kad node remembers and may be days old.
// A check asks every server and Kad for the sources, as for a download, and only counts them: no
// source is contacted.
class CNeRvOuXSourceTally
{
public:
	// IP, in the byte order of an eD2k HighID, and TCP port.
	typedef std::pair<std::uint32_t, std::uint16_t> Address;

	void AddAnswer(const Address &server) { m_answered.insert(server); }
	// The same client reported by two servers, or by a server and Kad, counts once.
	void AddDirect(const Address &client)
	{
		m_direct.insert(client);
		m_callback.erase(client);
	}
	// A firewalled client Kad knows how to call.
	void AddKadCallback(const Address &client)
	{
		if (m_direct.count(client) == 0) {
			m_callback.insert(client);
		}
	}
	// A server's LowIDs are numbers of its own, so a second answer replaces the first.
	void SetLowIds(const Address &server, std::uint32_t count)
	{
		if (count != 0) {
			m_lowIds[server] = count;
		} else {
			m_lowIds.erase(server);
		}
	}

	std::size_t Answered() const { return m_answered.size(); }
	std::size_t Direct() const { return m_direct.size(); }
	std::size_t KadCallback() const { return m_callback.size(); }
	const std::map<Address, std::uint32_t> &LowIds() const { return m_lowIds; }

private:
	std::set<Address> m_answered;
	std::set<Address> m_direct;
	std::set<Address> m_callback;
	std::map<Address, std::uint32_t> m_lowIds;
};

// The checks of this session. Main thread only, as the sockets that feed it.
namespace NeRvOuXSourceCheck
{
struct Check
{
	CNeRvOuXSourceTally tally;
	std::uint64_t size = 0;
	std::uint64_t startedAt = 0;
	std::uint32_t asked = 0;       // servers
	std::uint32_t kadSearchID = 0; // 0: Kad not asked
};

enum class EStart
{
	Started,
	Running, // already, or finished a moment ago
	Busy,    // too many at once
	Offline, // neither eD2k nor Kad
};

EStart Start(const CMD4Hash &hash, std::uint64_t size);
// Null when the file was not checked lately.
const Check *Find(const CMD4Hash &hash);
bool IsRunning(const Check &check);

// Hooks. Those for servers look at the records from the current position on and leave it there.
void OnServerSources(const CMD4Hash &hash,
	const CMemFile &packet,
	std::uint32_t serverIP,
	std::uint16_t serverPort,
	bool obfuscated,
	bool weAdvertisedIPv6);
void OnKadSource(std::uint32_t searchID, std::uint8_t type, std::uint32_t ip, std::uint16_t tcpPort);
// The size a Kad source request needs; 0 for a file that is not being checked.
std::uint64_t GetSize(const CMD4Hash &hash);
}

#endif // NERVOUXSOURCECHECK_H
