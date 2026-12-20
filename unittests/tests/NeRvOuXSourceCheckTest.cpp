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

#include "NeRvOuXSourceCheck.h"

using namespace muleunit;

DECLARE_SIMPLE(NeRvOuXSourceCheck)

typedef CNeRvOuXSourceTally::Address Address;

TEST(NeRvOuXSourceCheck, ClientReportedTwiceCountsOnce)
{
	CNeRvOuXSourceTally tally;
	tally.AddDirect(Address(0x01020304, 4662));
	tally.AddDirect(Address(0x01020304, 4662));
	tally.AddDirect(Address(0x01020304, 4663));
	ASSERT_EQUALS(static_cast<size_t>(2), tally.Direct());
}

TEST(NeRvOuXSourceCheck, DirectWinsOverKadCallback)
{
	CNeRvOuXSourceTally tally;
	tally.AddKadCallback(Address(0x01020304, 4662));
	ASSERT_EQUALS(static_cast<size_t>(1), tally.KadCallback());
	tally.AddDirect(Address(0x01020304, 4662));
	tally.AddKadCallback(Address(0x01020304, 4662));
	ASSERT_EQUALS(static_cast<size_t>(1), tally.Direct());
	ASSERT_EQUALS(static_cast<size_t>(0), tally.KadCallback());
}

TEST(NeRvOuXSourceCheck, LowIdsAreReplacedByServer)
{
	CNeRvOuXSourceTally tally;
	tally.SetLowIds(Address(1, 4232), 3);
	tally.SetLowIds(Address(2, 4232), 1);
	tally.SetLowIds(Address(1, 4232), 2);
	ASSERT_EQUALS(static_cast<size_t>(2), tally.LowIds().size());
	ASSERT_EQUALS(2u, tally.LowIds().begin()->second);
	tally.SetLowIds(Address(1, 4232), 0);
	ASSERT_EQUALS(static_cast<size_t>(1), tally.LowIds().size());
}

TEST(NeRvOuXSourceCheck, AnswerWithoutSourcesIsStillAnAnswer)
{
	CNeRvOuXSourceTally tally;
	tally.AddAnswer(Address(1, 4232));
	tally.AddAnswer(Address(1, 4232));
	ASSERT_EQUALS(static_cast<size_t>(1), tally.Answered());
	ASSERT_EQUALS(static_cast<size_t>(0), tally.Direct());
}
