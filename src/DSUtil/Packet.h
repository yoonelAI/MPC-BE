/*
 * (C) 2006-2023 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once

#include <deque>
#include <mutex>
#include <mpc_defines.h>

#define PACKET_AAC_RAW 0x0001

 // CPacket

class CPacket : public std::vector<BYTE>
{
public:
	DWORD TrackNumber      = 0;
	BOOL bDiscontinuity    = FALSE;
	BOOL bSyncPoint        = FALSE;
	REFERENCE_TIME rtStart = INVALID_TIME;
	REFERENCE_TIME rtStop  = INVALID_TIME;
	AM_MEDIA_TYPE* pmt     = nullptr;

	UINT32 Flag            = 0;
	bool bBDNavMark        = false; // BDMenu: first timed packet after a navigation time marker
	LONG nBDNavMarkArm     = 0;     // BDMenu: id of that marker
	LONG nBDNavEpoch       = 0;     // BDMenu: clip (time stamp epoch) the packet was demuxed in
	// BDMenu P-1 (audio gap fill): a synthetic silent packet inserted by the splitter while the disc
	// plays a clip that has no audio at all. Its time stamps are already final stream times, so the
	// demuxer must NOT subtract m_rtStart or re-time it through BDNavTimePacket().
	bool bBDNavSilence     = false;

	~CPacket();

	bool SetCount(const size_t newsize);
	void SetData(const CPacket& packet);
	void SetData(const void* ptr, const size_t size);
	void AppendData(const CPacket& packet);
	void AppendData(const void* ptr, const size_t size);
	void RemoveHead(const size_t size);
};

// CPacketQueue

class CPacketQueue
{
	std::mutex m_mutex;
	size_t m_size = 0;
	std::deque<std::unique_ptr<CPacket>> m_deque;

public:
	void Add(std::unique_ptr<CPacket>& p);
	std::unique_ptr<CPacket> Remove();
	void RemoveSafe(std::unique_ptr<CPacket>& p, size_t& count);
	void RemoveAll();
	// BDMenu D-12 follow-up (2026-12-09): the media type of the last queued packet that still carries
	// one. A media type change travels on a packet (BaseSplitter.cpp: p->pmt = m_mtnew[...], then the
	// entry is erased from m_mtnew), so clearing the queue before that packet went downstream loses the
	// change for good. DeliverBeginFlush() reads it here first and re-arms it on the next packet.
	bool GetLastMediaType(CMediaType& mt);
	const size_t GetCount();
	const size_t GetSize();
	const REFERENCE_TIME GetDuration();
};
