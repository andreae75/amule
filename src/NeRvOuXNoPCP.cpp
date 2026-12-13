//
// This file is part of the aMule Project.
//
// Copyright (c) 2003-2026 aMule Team ( https://amule-org.github.io )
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
// along with this program; if not, write to the Free Software Foundation,
// Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301, USA.
// If not, see <https://www.gnu.org/licenses/>.
//

// NeRvOuX: stands in for PCPManager.cpp when ENABLE_PCP is off, the fork's default. PCP asks the
// router to open a port, like UPnP, so none of its code is built and this manager does nothing:
// it holds no lease and reports a failed one. Upstream's callers stay untouched.

#include "PCPManager.h"

namespace pcp
{

PCPManager::PCPManager(PinholeProtocol, Discovery, Factory, std::chrono::milliseconds)
{
}

PCPManager::~PCPManager() = default;

void PCPManager::SetTarget(const boost::asio::ip::address_v6 &, std::uint16_t)
{
}

void PCPManager::ClearTarget()
{
}

void PCPManager::StandBy()
{
}

void PCPManager::Stop()
{
}

LeaseSnapshot PCPManager::LeaseState() const
{
	LeaseSnapshot lease{};
	lease.active = false;
	lease.failed = true;
	return lease;
}

} // namespace pcp
