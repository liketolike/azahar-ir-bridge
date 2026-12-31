// SPDX-License-Identifier: GPL-3.0-or-later
#include "ir_bridge_protocol.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace IrBridgeProtocol;
using Bytes = std::vector<std::uint8_t>;

void TestFragmentedAndCoalescedFrames() {
    const Bytes payload{1, 2, 3, 4};
    const auto first = EncodeFrame(Channel::IrU, payload);
    const auto second = EncodeFrame(Channel::IrUser, {});
    Bytes stream = first;
    stream.insert(stream.end(), second.begin(), second.end());
    stream.insert(stream.end(), first.begin(), first.end());

    for (std::size_t split = 0; split <= stream.size(); ++split) {
        FrameParser parser;
        std::vector<Frame> frames;
        const std::span<const std::uint8_t> bytes{stream};
        assert(parser.Feed(bytes.first(split), frames));
        assert(parser.Feed(bytes.subspan(split), frames));
        assert(frames.size() == 3);
        assert(frames[0].channel == Channel::IrU && frames[0].payload == payload);
        assert(frames[1].channel == Channel::IrUser && frames[1].payload.empty());
        assert(frames[2].channel == Channel::IrU && frames[2].payload == payload);
    }

    FrameParser parser;
    std::vector<Frame> frames;
    for (const auto byte : stream) {
        assert(parser.Feed(std::span<const std::uint8_t>{&byte, 1}, frames));
    }
    assert(frames.size() == 3 && frames[2].payload == payload);
}

void TestParserResetAndLimits() {
    FrameParser parser;
    std::vector<Frame> frames;
    const Bytes zero_length{0, 0, 0, 0};
    assert(!parser.Feed(zero_length, frames));
    assert(parser.HasError());
    parser.Reset();
    const Bytes oversized{0, 0x10, 0, 1};
    assert(!parser.Feed(oversized, frames));
    parser.Reset();
    Bytes payload(MaxFramePayload, 0x5a);
    const auto frame = EncodeFrame(Channel::IrU, payload);
    assert(parser.Feed(std::span<const std::uint8_t>{frame}.first(17), frames));
    assert(frames.empty());
    assert(parser.Feed(std::span<const std::uint8_t>{frame}.subspan(17), frames));
    assert(frames.size() == 1 && frames.front().payload == payload);
}

void TestChunkingAndQueue() {
    Bytes data(BridgeFrameChunkPayload * 2 + 7, 42);
    const auto chunks = SplitBridgePayload(data);
    assert(chunks.size() == 3 && chunks[0].size() == BridgeFrameChunkPayload);
    assert(chunks[1].size() == BridgeFrameChunkPayload && chunks[2].size() == 7);
    assert(SplitIrNopPayload(data, 0).empty());
    assert(SplitIrNopPayload({}, 10).size() == 1);
    assert(IrNopChunkPayloadForCapacity(4) == 0);
    assert(IrNopChunkPayloadForCapacity(5) == 1);
    assert(IrNopChunkPayloadForCapacity(100) == 95);
    assert(IrNopChunkPayloadForCapacity(100000) == IrNopMaxPayload);

    BoundedPacketQueue queue(4);
    const Bytes packet{1, 2, 3};
    assert(queue.Push(packet));
    assert(!queue.Push(packet));
    assert(queue.Bytes() == 3 && queue.DroppedPackets() == 1 && queue.DroppedBytes() == 3);
    assert(queue.Front() == packet);
    queue.PopFront();
    assert(queue.Empty() && queue.Bytes() == 0);
}

void TestGeneration() {
    LinkGeneration generation;
    assert(!generation.IsCurrent(0));
    const auto old = generation.Begin();
    assert(generation.IsCurrent(old));
    generation.Invalidate();
    assert(!generation.IsCurrent(old));
    const auto current = generation.Begin();
    assert(current != old && generation.IsCurrent(current) && !generation.IsCurrent(old));
}

int main() {
    TestFragmentedAndCoalescedFrames();
    TestParserResetAndLimits();
    TestChunkingAndQueue();
    TestGeneration();
    std::cout << "IR bridge protocol tests passed\n";
}
