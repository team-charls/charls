// SPDX-FileCopyrightText: © 2027 Team CharLS
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

namespace charls::test {

// Writes JPEG-LS scan data: MSB first, with a stuffed 0 bit after every 0xFF byte.
class scan_writer final
{
public:
    explicit scan_writer(std::vector<uint8_t>& destination) : destination_{destination}
    {
    }

    void put(const uint32_t value, const int bit_count)
    {
        for (int i{bit_count - 1}; i >= 0; --i)
        {
            byte_ = static_cast<uint8_t>(byte_ << 1 | ((value >> i) & 1));
            if (++count_ == capacity_)
            {
                emit();
            }
        }
    }

    void flush()
    {
        while (count_ != 0 || capacity_ == 7)
        {
            put(0, 1);
        }
    }

    // Golomb escape code: zeros, a 1 bit and (mapped value - 1) in qbpp (16) bits.
    void put_escape_code(int zero_count, const uint32_t mapped_value)
    {
        for (; zero_count > 0; --zero_count)
        {
            put(0, 1);
        }
        put(1, 1);
        put(mapped_value - 1, 16);
    }

private:
    void emit()
    {
        destination_.push_back(byte_);
        capacity_ = byte_ == 0xFF ? 7 : 8;
        byte_ = 0;
        count_ = 0;
    }

    std::vector<uint8_t>& destination_;
    uint8_t byte_{};
    int count_{};
    int capacity_{8};
};

} // namespace charls::test
