#pragma once

#include "Drivers/Include/Audio/Sndfile/AudioData.h"
#include "Dependencies/Include/sndfile/sndfile.h"

#include <cstdint>
#include <string>

namespace chaos::audio::sndfile {

    /**
     * @brief libsndfile 解码器。
     * 解码结果统一为 16 位交错 PCM，可直接用于 OpenAL 的
     * `AL_FORMAT_MONO16` / `AL_FORMAT_STEREO16`。
     * 资源由析构函数释放，不可拷贝，可通过移动转移所有权。
     */
    class SoundFile {
    private:
        SNDFILE* _file = nullptr;       // sndfile 文件句柄
        std::uint32_t _sampleRate = 0;  // 采样率
        std::uint16_t _channels = 0;    // 声道数
        std::uint64_t _frames = 0;      // 帧数
        std::string _lastError;         // 最后一次错误

        static constexpr sf_count_t CHUNK_FRAMES = 4096;

    public:
        /**
         * @brief 构造空解码器，不打开任何文件。
         */
        SoundFile() = default;

        /**
         * @brief 析构时自动关闭文件。
         */
        ~SoundFile();

        /**
         * @brief 拷贝构造已删除，禁止拷贝。
         */
        SoundFile(const SoundFile&) = delete;

        /**
         * @brief 拷贝赋值已删除，禁止拷贝。
         */
        SoundFile& operator=(const SoundFile&) = delete;

        /**
         * @brief 移动构造，接管文件句柄，源对象归为空状态。
         */
        SoundFile(SoundFile&& other) noexcept;

        /**
         * @brief 移动赋值，先释放自身资源再接管，源对象归为空状态。
         */
        SoundFile& operator=(SoundFile&& other) noexcept;

        /**
         * @brief 打开音频文件。
         * @param path 文件路径。
         * @return 打开成功返回 `true`；已打开或失败返回 `false`。
         */
        bool open(const std::string& path);

        /**
         * @brief 关闭文件。幂等，重复调用安全。
         * @return 关闭成功返回 `true`，文件未打开返回 `false`。
         */
        bool close();

        /**
         * @brief 查询文件是否已打开。
         * @return 文件已打开返回 `true`。
         */
        bool isOpen() const;

        /**
         * @brief 获取采样率。
         * @return 采样率，未打开时为 `0`。
         */
        std::uint32_t sampleRate() const;

        /**
         * @brief 获取声道数。
         * @return 声道数，未打开时为 `0`。
         */
        std::uint16_t channels() const;

        /**
         * @brief 获取总帧数。
         * @return 总帧数；部分格式无法预先确定时为 `0`。
         */
        std::uint64_t frameCount() const;

        /**
         * @brief 读取整个文件到 `AudioData`。
         * @param out 成功时填充；失败时被清空。
         * @return 读取成功返回 `true`。
         */
        bool readAll(AudioData& out);

        /**
         * @brief 获取最近一次错误信息。
         * @return 错误信息，无错误时为空字符串。
         */
        const std::string& lastError() const;

        /**
         * @brief 便捷接口：打开并读取整个文件。
         * @param path 文件路径。
         * @param out 成功时填充；失败时被清空。
         * @param error 非空时写入错误信息。
         * @return 读取成功返回 `true`。
         */
        static bool load(const std::string& path, AudioData& out,
            std::string* error = nullptr);
    };

}
