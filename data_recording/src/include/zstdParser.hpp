#include <iostream>
#include <fstream>
#include <vector>
#include <zstd.h>
#include <cstring>

class ZstdReader
{
public:
    ZstdReader(const std::string &filename) : input_file(filename, std::ios::binary)
    {
        if (!input_file.is_open())
        {
            throw std::runtime_error("Could not open file");
        }

        dctx = ZSTD_createDCtx();
        in_buf.resize(ZSTD_DStreamInSize());
        out_buf.resize(ZSTD_DStreamOutSize());

        // Initialize the ZSTD buffers
        z_in = {in_buf.data(), 0, 0};
        z_out = {out_buf.data(), out_buf.size(), 0};
    }

    ~ZstdReader()
    {
        ZSTD_freeDCtx(dctx);
    }

    // The "Black Box" function you requested
    template <typename T>
    bool read(T &packet)
    {
        return readBytes(reinterpret_cast<char *>(&packet), sizeof(T));
    }

    // Generic read for raw bytes
    bool readBytes(char *dest, size_t bytes_needed)
    {
        size_t bytes_copied = 0;

        while (bytes_copied < bytes_needed)
        {
            // 1. If we have leftover decompressed data in out_buf, use it first
            size_t available = z_out.pos - out_consumed;
            if (available > 0)
            {
                size_t to_copy = std::min(available, bytes_needed - bytes_copied);
                std::memcpy(dest + bytes_copied, out_buf.data() + out_consumed, to_copy);

                bytes_copied += to_copy;
                out_consumed += to_copy;
                continue;
            }

            // 2. If we reach here, out_buf is empty. We need to decompress more.
            // But first, do we need to read more from the physical file?
            if (z_in.pos == z_in.size)
            {
                input_file.read(in_buf.data(), in_buf.size());
                z_in.size = input_file.gcount();
                z_in.pos = 0;

                if (z_in.size == 0)
                {
                    return false; // End of file reached
                }
            }

            // 3. Decompress from in_buf to out_buf
            z_out.pos = 0; // Reset output pointer to start filling out_buf again
            out_consumed = 0;

            size_t const ret = ZSTD_decompressStream(dctx, &z_out, &z_in);
            if (ZSTD_isError(ret))
            {
                throw std::runtime_error(ZSTD_getErrorName(ret));
            }
        }

        return true;
    }

private:
    std::ifstream input_file;
    ZSTD_DCtx *dctx;

    std::vector<char> in_buf;
    std::vector<char> out_buf;

    ZSTD_inBuffer z_in;
    ZSTD_outBuffer z_out;
    size_t out_consumed = 0; // Tracks how much of z_out we've handed to the user
};