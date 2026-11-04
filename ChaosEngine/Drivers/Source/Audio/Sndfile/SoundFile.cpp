#include "Drivers/Include/Audio/Sndfile/SoundFile.h"

#include "Dependencies/Include/sndfile/sndfile.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace chaos::audio::sndfile {


    SoundFile::~SoundFile()
    {
        close();
    }


    SoundFile::SoundFile(SoundFile&& other) noexcept
        : _file(other._file),
        _sampleRate(other._sampleRate),
        _channels(other._channels),
        _frames(other._frames),
        _lastError(std::move(other._lastError))
    {
        other._file = nullptr;
        other._sampleRate = 0;
        other._channels = 0;
        other._frames = 0;
    }


    SoundFile& SoundFile::operator=(SoundFile&& other) noexcept
    {
        if (this != &other)
        {
            close();

            _file = other._file;
            _sampleRate = other._sampleRate;
            _channels = other._channels;
            _frames = other._frames;
            _lastError = std::move(other._lastError);

            other._file = nullptr;
            other._sampleRate = 0;
            other._channels = 0;
            other._frames = 0;
        }
        return *this;
    }


    bool SoundFile::open(const std::string& path)
    {
        if (_file)
        {
            _lastError = "file already open";
            return false;
        }

        if (path.empty())
        {
            _lastError = "empty path";
            return false;
        }

        SF_INFO info{};
        SNDFILE* file = sf_open(path.c_str(), SFM_READ, &info);
        if (!file)
        {
            _lastError = sf_strerror(nullptr);
            return false;
        }

        if (info.channels <= 0 || info.samplerate <= 0)
        {
            sf_close(file);
            _lastError = "invalid audio format";
            return false;
        }

        _lastError.clear();

        _file = file;
        _sampleRate = static_cast<std::uint32_t>(info.samplerate);
        _channels = static_cast<std::uint16_t>(info.channels);
        _frames = info.frames > 0 ? static_cast<std::uint64_t>(info.frames) : 0;
        return true;
    }


    bool SoundFile::close()
    {
        if (!_file) return false;

        sf_close(_file);
        _file = nullptr;
        _sampleRate = 0;
        _channels = 0;
        _frames = 0;
        return true;
    }


    bool SoundFile::isOpen() const
    {
        return _file != nullptr;
    }


    std::uint32_t SoundFile::sampleRate() const
    {
        return _sampleRate;
    }


    std::uint16_t SoundFile::channels() const
    {
        return _channels;
    }


    std::uint64_t SoundFile::frameCount() const
    {
        return _frames;
    }




    // Buffer* AudioPlayer::loadAudioFile(std::string filename, std::string new_bufferName)
    // {
    //     if (!this->_makeCurrent()) return nullptr;

    //     // get information of audio file
    //     SF_INFO info;
    //     SNDFILE* file = sf_open(filename.c_str(), SFM_READ, &info);
    //     if (!file) return nullptr;  // failed to open the file

    //     // read data from file
    //     sf_count_t size = info.frames * info.channels;
    //     std::vector<short> buf(size);
    //     sf_read_short(file, buf.data(), size);
    //     // sf_read_int(file, buf.data(), size);
    //     sf_close(file);

    //     // infer the format
    //     ALenum format = (info.channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;

    //     size_t new_size = this->buffers.size() + 1;

    //     // set default name if target name is empty
    //     if (new_bufferName == "") new_bufferName = "Buffer " + std::to_string(new_size);
    //     else for (auto& buffer : this->buffers)
    //     {
    //         if (buffer->name == new_bufferName) return nullptr; // the buffer with this name has already existed
    //     }

    //     // allocate memory
    //     this->buffers.resize(new_size, new Buffer());
    //     auto& _new_buffer = this->buffers.back();

    //     // generate and initialize buffer
    //     alGenBuffers(1, &_new_buffer->_bufferID);
    //     // alBufferi(_new_buffer->_bufferID, AL_FREQUENCY, info.samplerate);
    //     alBufferData(_new_buffer->_bufferID, format, buf.data(), static_cast<ALsizei>(size * sizeof(short)), info.samplerate);
    //     alBufferf(_new_buffer->_bufferID, AL_GAIN, 0.1);
    //     _new_buffer->_audioPlayer = this;
    //     _new_buffer->name = new_bufferName;

    //     return _new_buffer;
    // }

    bool SoundFile::readAll(AudioData& out)
    {
        out = {};

        if (!_file)
        {
            _lastError = "file not open";
            return false;
        }

        out.sampleRate = _sampleRate;
        out.channels = _channels;

        const std::size_t chunkSamples = static_cast<std::size_t>(CHUNK_FRAMES) * _channels;
        std::vector<std::int16_t> chunk(chunkSamples);

        // sf_readf_short(_file);

        for (;;)
        {
            const sf_count_t read = sf_readf_short(
                _file,
                reinterpret_cast<short*>(chunk.data()),
                CHUNK_FRAMES
            );

            if (read <= 0)
            {
                if (sf_error(_file) != SF_ERR_NO_ERROR)
                {
                    _lastError = sf_strerror(_file);
                    out = {};
                    return false;
                }
                break;   // EOF
            }

            out.samples.insert(
                out.samples.end(),
                chunk.begin(),
                chunk.begin() + static_cast<std::size_t>(read) * _channels
            );
        }

        return true;
    }


    const std::string& SoundFile::lastError() const
    {
        return _lastError;
    }


    bool SoundFile::load(const std::string& path, AudioData& out,
        std::string* error)
    {
        SoundFile file;

        if (!file.open(path))
        {
            if (error) *error = file.lastError();
            return false;
        }

        if (!file.readAll(out))
        {
            if (error) *error = file.lastError();
            return false;
        }

        return true;
    }

}
