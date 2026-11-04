#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace chaos::audio::sndfile {

    /**
     * @brief CPU 侧解码后的音频数据，16 位 PCM，交错排列（LRLRLR...）。
     */
    struct AudioData {
        std::vector<std::int16_t> samples;   // 交错采样数据
        std::uint32_t sampleRate = 0;        // 采样率
        std::uint16_t channels = 0;          // 声道数

        /**
         * @brief 帧数 = 采样数 / 声道数。
         * @return 帧数，未设置声道数时返回 `0`。
         */
        std::size_t frameCount() const
        {
            return channels ? samples.size() / channels : 0;
        }

        /**
         * @brief 检查采样数据是否为空。
         * @return 采样数据为空时返回 `true`。
         */
        bool empty() const
        {
            return samples.empty();
        }
    };

}
