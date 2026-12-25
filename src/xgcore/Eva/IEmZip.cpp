#include <string.h>

#include "Eva/EmZipImpl.h"
#include "XG/Heap.h"

// zlib, called by address.
extern "C" unsigned long crc32(unsigned long crc, const unsigned char* buf, unsigned int len);  // sub_180008f20
extern "C" int deflate(XG::Eva::EmZipStream* stream, int flush);                                // sub_1800095b0
extern "C" int deflateEnd(XG::Eva::EmZipStream* stream);                                        // sub_180009e50
extern "C" int inflateInit(XG::Eva::EmZipStream* stream);                                       // sub_18000b5e0
extern "C" int inflate(XG::Eva::EmZipStream* stream);                                           // sub_18000b790
extern "C" int inflateEnd(XG::Eva::EmZipStream* stream);                                        // sub_18000cea0

// The memory of zlib comes from the heap.
extern "C" void* sub_18009e6c0(void* opaque, unsigned int items, unsigned int size);
extern "C" void sub_18009e6f0(void* opaque, void* address);

namespace XG {
namespace Eva {

namespace {
enum { FLUSH_NONE = 0, FLUSH_FINISH = 4 };
enum { Z_STREAM_END = 1, Z_NEED_DICT = 2, Z_DATA_ERROR = -3, Z_MEM_ERROR = -4, Z_BUF_ERROR = -5 };
enum { GZIP_CHECKSUM = 0x02, GZIP_EXTRA = 0x04, GZIP_NAME = 0x08, GZIP_COMMENT = 0x10, GZIP_TRAILER_SIZE = 8 };

inline unsigned int addCrc(unsigned int crc, const unsigned char* data, unsigned int size) {
    if (!data) return 0;
    return crc32(crc, data, size);
}

inline int statusOf(int error) {
    if (error == Z_BUF_ERROR) return EmZipImpl::ERROR_BUFFER;
    if (error == Z_MEM_ERROR) return EmZipImpl::ERROR_MEMORY;
    if (error == Z_DATA_ERROR) return EmZipImpl::ERROR_BAD_DATA;
    return EmZipImpl::ERROR_FAILED;
}

inline bool isGzip(const unsigned char* data) { return data[0] == 0x1f && data[1] == 0x8b; }

inline unsigned int read32(const unsigned char* data) {
    return (((((data[3] << 8) | data[2]) << 8) | data[1]) << 8) | data[0];
}

template <class T>
inline void write32(unsigned char* out, const T& value) {
    out[0] = static_cast<unsigned char>(value);
    out[1] = static_cast<unsigned char>(value >> 8);
    out[2] = static_cast<unsigned char>(value >> 16);
    out[3] = static_cast<unsigned char>(value >> 24);
}

inline int gzipSize(const unsigned char* data, int size) {
    if (!isGzip(data)) return -1;
    return read32(data + size - 4);
}

inline unsigned int gzipCrc(const unsigned char* data, int size) {
    if (!isGzip(data)) return 0;
    const __int64 offset = size - GZIP_TRAILER_SIZE;
    return (((((data[offset + 3] << 8) | data[offset + 2]) << 8) | data[offset + 1]) << 8) | data[offset];
}
}  // namespace

inline void EmZipImpl::SetError(int error) {
    m_status = statusOf(error);
}

int EmZipImpl::Compress(const void* data, int size, unsigned int flags) {
    BeginCompress(data, size, flags);
    ProcessCompress(-1);
    return m_status == STATUS_DONE ? 0 : -1;
}

int EmZipImpl::Decompress(const void* data, int size, unsigned int flags) {
    BeginDecompress(data, size, flags);
    ProcessDecompress(-1);
    return m_status == STATUS_DONE ? 0 : -1;
}

int EmZipImpl::Process(int size) {
    if (m_status != STATUS_READY && m_status != STATUS_RUNNING) return 0;
    switch (m_mode) {
    case MODE_COMPRESS: return ProcessCompress(size);
    case MODE_DECOMPRESS: return ProcessDecompress(size);
    }
    return 0;
}

int EmZipImpl::ProcessCompress(int size) {
    if (size == -1) size = m_size;
    const unsigned char* input = m_stream.next_in;
    m_status = STATUS_RUNNING;
    size = min(static_cast<int>(m_size - m_stream.total_in), size);
    m_stream.avail_in = size;
    int error;
    if (size == 0) {
        error = deflate(&m_stream, FLUSH_FINISH);
    } else {
        error = deflate(&m_stream, FLUSH_NONE);
        size -= m_stream.avail_in;
        m_processed += size;
        m_crc = addCrc(m_crc, input, size);
    }

    if (error == Z_STREAM_END) {
        error = deflateEnd(&m_stream);
        m_output_size = m_stream.total_out;
        if (error == 0) {
            if (m_flags & FLAG_EMZ) {
                m_output_size = m_stream.total_out + 0x10;
                reinterpret_cast<EMZ_HEADER*>(m_output)->crc = m_crc;
            } else {
                m_output_size = m_stream.total_out + 0x12;
                unsigned char* trailer = m_output + (m_stream.total_out + 10);
                write32(trailer, m_crc);
                write32(trailer + 4, m_size);
            }
            m_status = STATUS_DONE;
        } else {
            SetError(error);
        }
    } else if (error != 0) {
        deflateEnd(&m_stream);
        SetError(error);
    } else if (m_stream.total_in >= static_cast<unsigned int>(m_size)) {
        ProcessCompress(0);
    }
    return size;
}

int EmZipImpl::ProcessDecompress(int size) {
    if (size == -1) size = m_size;
    EmZipStream* stream = &m_stream;
    const unsigned char* output = stream->next_out;
    const unsigned int total = stream->total_out;
    size = min(static_cast<int>(m_size - stream->total_in), size);
    m_status = STATUS_RUNNING;
    stream->avail_in = size;
    const int error = inflate(stream);
    size -= stream->avail_in;
    const unsigned int output_size = stream->total_out;
    m_crc = addCrc(m_crc, output, output_size - total);
    m_processed += size;

    if (error == Z_STREAM_END) {
        m_output_size = output_size;
        const int end_error = inflateEnd(stream);
        if (end_error == 0) {
            if (m_crc == m_expected_crc && m_output_size == m_expected_size) m_status = STATUS_DONE;
            else SetError(Z_DATA_ERROR);
        } else {
            SetError(end_error);
        }
    } else if (error != 0) {
        inflateEnd(stream);
        if (error == Z_NEED_DICT || (error == Z_BUF_ERROR && stream->avail_in == 0)) {
            SetError(Z_DATA_ERROR);
        } else {
            SetError(error);
        }
    }
    return size;
}

// Takes the own format and gzip files.
void EmZipImpl::BeginDecompress(const void* data, int size, unsigned int flags) {
    if (m_status != STATUS_NONE) return;
    m_stream.zalloc = sub_18009e6c0;
    m_mode = MODE_DECOMPRESS;
    m_stream.zfree = sub_18009e6f0;
    m_flags = flags;
    m_stream.opaque = nullptr;
    m_stream.next_in = nullptr;
    m_stream.avail_in = 0;

    const unsigned char* bytes = static_cast<const unsigned char*>(data);
    const EMZ_HEADER* header = static_cast<const EMZ_HEADER*>(data);
    if (memcmp(header->magic, "#EMZ", sizeof(header->magic)) == 0) {
        m_expected_size = header->size;
        m_expected_crc = header->crc;
        m_input = bytes + header->offset;
        m_stream.next_in = m_input;
        m_size = size - header->offset;
        m_processed = 0;
    } else if (bytes[0] == 0x1f && bytes[1] == 0x8b && bytes[2] == 8) {
        const unsigned char gzip_flags = bytes[3];
        const unsigned char* input = bytes + 10;
        int header_size = 10;
        if (gzip_flags & GZIP_EXTRA) {
            const __int64 extra = static_cast<short>(input[1] << 8) | static_cast<__int64>(input[0]);
            input += 2;
            input += extra;
            header_size += static_cast<int>(extra) + 2;
        }
        if (gzip_flags & GZIP_NAME) {
            while (*input) ++input, ++header_size;
            ++input, ++header_size;
        }
        if (gzip_flags & GZIP_COMMENT) {
            while (*input) ++input, ++header_size;
            ++input, ++header_size;
        }
        if (gzip_flags & GZIP_CHECKSUM) {
            input += 2;
            header_size += 2;
        }
        m_input = input;
        m_stream.next_in = input;
        m_processed = 0;
        m_size = size - header_size - GZIP_TRAILER_SIZE;
        m_expected_size = gzipSize(bytes, size);
        m_expected_crc = gzipCrc(bytes, size);
    } else {
        SetError(Z_DATA_ERROR);
        return;
    }

    const int error = inflateInit(&m_stream);
    if (error != 0) {
        SetError(error);
        return;
    }
    if (m_expected_size < 0) {
        SetError(Z_DATA_ERROR);
        return;
    }
    AllocateOutput();
    if (!m_output) {
        SetError(Z_MEM_ERROR);
        return;
    }
    m_stream.next_out = m_output;
    m_stream.avail_out = m_expected_size;
    m_crc = 0;
    m_status = STATUS_READY;
}

IEmZip::IEmZip() {}

IEmZip::~IEmZip() {}

void IEmZip::Uninstantiate() {
    delete this;
}

int IEmZip::IsComplete() const {
    return GetStatus() == 3;
}

int IEmZip::IsError() const {
    return GetStatus() < 0;
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
IEmZip* IEmZip::Instantiate(const char* name, int line, const char* file, void* allocator) {
    (void)allocator;
    return new (name, line, file) EmZipImpl();
}

}  // namespace Eva
}  // namespace XG
