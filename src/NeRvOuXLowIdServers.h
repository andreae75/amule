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


#ifndef NERVOUXLOWIDSERVERS_H
#define NERVOUXLOWIDSERVERS_H

#include <cstdint>
#include <map>
#include <utility>

// NeRvOuX: how many LowID sources each server last reported for one file.
//
// A LowID source of a server we are not on is accepted, found to have no route and dropped
// (CUpDownClient::TryToContact), so the source count says 0 and the file looks dead. This keeps
// what the server said, to tell "nobody has it" from "somebody has it, over there".
class CNeRvOuXLowIdServers
{
public:
	// Servers are asked every UDPSERVERREASKTIME (about 22 minutes) and one with no sources does
	// not answer, so an entry not renewed over three rounds is gone.
	static constexpr std::uint64_t MAX_AGE_MS = 3 * 1300000;

	struct Entry
	{
		std::uint32_t count;
		std::uint64_t seenAt;
	};
	// Key: the server's IP, in the byte order CServer::GetIP() has, and its TCP port.
	typedef std::map<std::pair<std::uint32_t, std::uint16_t>, Entry> Map;

	// A server's answer replaces its last one. True when what GetAll() shows has changed.
	bool Record(std::uint32_t ip, std::uint16_t port, std::uint32_t count, std::uint64_t now)
	{
		const Map::key_type key(ip, port);
		const Map::iterator it = m_servers.find(key);
		if (count == 0) {
			if (it == m_servers.end()) {
				return false;
			}
			m_servers.erase(it);
			return true;
		}
		const bool changed = it == m_servers.end() || it->second.count != count;
		m_servers[key] = Entry{ count, now };
		return changed;
	}

	// True when an entry was dropped.
	bool Expire(std::uint64_t now)
	{
		bool changed = false;
		for (Map::iterator it = m_servers.begin(); it != m_servers.end();) {
			if (now - it->second.seenAt > MAX_AGE_MS) {
				it = m_servers.erase(it);
				changed = true;
			} else {
				++it;
			}
		}
		return changed;
	}

	const Map &GetAll() const { return m_servers; }

	// GetAll() less the LowID sources we are already in touch with, by server: one found through
	// Kad or source exchange is most likely the one its server reports.
	typedef std::map<Map::key_type, std::uint32_t> Counts;
	Counts GetUnreached(const Counts &reached) const
	{
		Counts left;
		for (const Map::value_type &server : m_servers) {
			const Counts::const_iterator it = reached.find(server.first);
			const std::uint32_t known = it != reached.end() ? it->second : 0;
			if (server.second.count > known) {
				left[server.first] = server.second.count - known;
			}
		}
		return left;
	}

private:
	Map m_servers;
};

#endif // NERVOUXLOWIDSERVERS_H
