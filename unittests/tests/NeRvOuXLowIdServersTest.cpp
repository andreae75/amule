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


#include <muleunit/test.h>

#include "NeRvOuXLowIdServers.h"

using namespace muleunit;

DECLARE_SIMPLE(NeRvOuXLowIdServers)

TEST(NeRvOuXLowIdServers, AnswerReplacesTheLastOne)
{
	CNeRvOuXLowIdServers servers;
	ASSERT_TRUE(servers.Record(1, 4232, 2, 1000));
	ASSERT_FALSE(servers.Record(1, 4232, 2, 2000));
	ASSERT_TRUE(servers.Record(1, 4232, 3, 3000));
	ASSERT_EQUALS(static_cast<size_t>(1), servers.GetAll().size());
	ASSERT_EQUALS(3u, servers.GetAll().begin()->second.count);
}

TEST(NeRvOuXLowIdServers, ServersAreToldApartByPort)
{
	CNeRvOuXLowIdServers servers;
	servers.Record(1, 4232, 2, 1000);
	servers.Record(1, 4661, 5, 1000);
	ASSERT_EQUALS(static_cast<size_t>(2), servers.GetAll().size());
}

TEST(NeRvOuXLowIdServers, NoLowIdClearsTheEntry)
{
	CNeRvOuXLowIdServers servers;
	ASSERT_FALSE(servers.Record(1, 4232, 0, 1000));
	servers.Record(1, 4232, 2, 1000);
	ASSERT_TRUE(servers.Record(1, 4232, 0, 2000));
	ASSERT_TRUE(servers.GetAll().empty());
}

TEST(NeRvOuXLowIdServers, OldEntriesExpireAndRenewedOnesStay)
{
	const std::uint64_t maxAge = CNeRvOuXLowIdServers::MAX_AGE_MS;
	CNeRvOuXLowIdServers servers;
	servers.Record(1, 4232, 2, 1000);
	servers.Record(2, 4232, 2, 1000);
	servers.Record(2, 4232, 2, 5000); // same count, but seen again
	ASSERT_FALSE(servers.Expire(1000 + maxAge));
	ASSERT_TRUE(servers.Expire(1001 + maxAge));
	ASSERT_EQUALS(static_cast<size_t>(1), servers.GetAll().size());
	ASSERT_EQUALS(2u, servers.GetAll().begin()->first.first);
}

TEST(NeRvOuXLowIdServers, SourcesAlreadyReachedAreNotCountedAgain)
{
	CNeRvOuXLowIdServers servers;
	servers.Record(1, 4232, 1, 1000);
	servers.Record(2, 4232, 3, 1000);
	servers.Record(3, 4232, 2, 1000);
	CNeRvOuXLowIdServers::Counts reached;
	reached[std::make_pair(1u, static_cast<std::uint16_t>(4232))] = 2; // more than it reported
	reached[std::make_pair(2u, static_cast<std::uint16_t>(4232))] = 1;
	reached[std::make_pair(3u, static_cast<std::uint16_t>(4661))] = 2; // another server there

	const CNeRvOuXLowIdServers::Counts left = servers.GetUnreached(reached);
	ASSERT_EQUALS(static_cast<size_t>(2), left.size());
	ASSERT_EQUALS(2u, left.begin()->second);
	ASSERT_EQUALS(3u, left.rbegin()->first.first);
	ASSERT_EQUALS(2u, left.rbegin()->second);
}
