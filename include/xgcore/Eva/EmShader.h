#pragma once
// Vertex, pixel and compute shaders and their containers. The containers keep
// the shaders by name; entries from m_user_start on were added by the game.
#include "XG/Api.h"
#include "XG/Heap.h"
#include "GE/Resource.h"
#include "Eva/EmArray.h"

namespace XG {
namespace Eva {

class EmDrawContext;
enum EmResult : int;

// An .emb archive: a table of (offset, size) entries and a table of names.
struct EMB_ENTRY {
    unsigned int offset;  // 0x00 from the entry itself
    unsigned int size;    // 0x04
};

struct EMB_HEADER {
    unsigned int magic;           // 0x00 "#EMB"
    unsigned char unk04[8];
    int count;                    // 0x0c
    unsigned char unk10[8];
    unsigned int entries_offset;  // 0x18
    unsigned int names_offset;    // 0x1c

    const EMB_ENTRY* GetEntries() const {
        return reinterpret_cast<const EMB_ENTRY*>(reinterpret_cast<const char*>(this) + entries_offset);
    }
    const void* GetData(int index) const {
        const EMB_ENTRY* entries = GetEntries();
        if (index < 0 || index >= count || !entries) return nullptr;
        const EMB_ENTRY* entry = &entries[index];
        if (!entry->offset) return nullptr;
        return reinterpret_cast<const char*>(entry) + entry->offset;
    }
    const char* GetName(int index) const {
        if (index < 0 || index >= count) return nullptr;
        const unsigned int* names =
            reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + names_offset);
        if (!names) return nullptr;
        return reinterpret_cast<const char*>(this) + names[index];
    }
    unsigned int GetSize(int index) const {
        const EMB_ENTRY* entries = GetEntries();
        if (index < 0 || index >= count || !entries) return 0;
        return entries[index].size;
    }
};

struct EmVertexShaderDesc {
    void* data;         // 0x00
    unsigned int size;  // 0x08
};

struct EmPixelShaderDesc {
    void* data;
    unsigned int size;
};

struct EmComputeShaderDesc {
    void* data;
    unsigned int size;
};

class XGCORE_API EmVertexShader {
public:
    EmVertexShader(void* allocator);
    virtual void Uninstantiate() { delete this; }  // [0]
    virtual ~EmVertexShader();                       // [1]

    static EmVertexShader* Instantiate(const char* file, int line, const char* name, void* allocator);
    EmResult Create(const EmVertexShaderDesc& desc);
    void Release();
    void ApplyVertexShader(EmDrawContext* context);
    void SetName(const char* name);
    const char* GetName() const;

    GE::VertexShader* m_shader;  // 0x08
    unsigned int m_fvf_flag;     // 0x10  vertex attributes the shader reads
    char m_name[0x20];           // 0x14
};

class XGCORE_API EmPixelShader {
public:
    EmPixelShader(void* allocator);
    virtual void Uninstantiate() { delete this; }  // [0]
    virtual ~EmPixelShader();                        // [1]

    EmResult Create(const EmPixelShaderDesc& desc);
    void Release();
    void ApplyPixelShader(EmDrawContext* context);
    void SetName(const char* name);

    GE::PixelShader* m_shader;  // 0x08
    char m_name[0x20];          // 0x10
};

class XGCORE_API EmComputeShader {
public:
    EmComputeShader(void* allocator);
    virtual void Uninstantiate() { delete this; }  // [0]
    virtual ~EmComputeShader();                      // [1]

    static EmComputeShader* Instantiate(const char* file, int line, const char* name, void* allocator);
    EmResult Create(const EmComputeShaderDesc& desc);
    void Release();
    void ApplyComputeShader(EmDrawContext* context);
    void SetName(const char* name);

    GE::ComputeShader* m_shader;  // 0x08
    char m_name[0x20];            // 0x10
};

#ifdef XGCORE_EXPORTS
// The pointer arrays of the containers own their storage.
template <class T>
struct EmShaderPtrArray : EmPtrArray<T> {
    EmShaderPtrArray() {
        this->m_data = static_cast<T**>(xgHeapAlloc(sizeof(T*), 16));
        this->m_capacity = 1;
        this->m_count = 0;
    }
    ~EmShaderPtrArray() {
        if (this->m_data) xgHeapFree(this->m_data);
    }
    void Add(T* item) {
        if (this->m_count == this->m_capacity) this->Reserve(this->m_capacity * 2);
        this->m_data[this->m_count] = item;
        ++this->m_count;
    }
    // Releases and uninstantiates every shader (sub_1800b7880; folds for all three).
    __declspec(noinline) void ReleaseAll();
};
#endif

class XGCORE_API EmVsContainer {
public:
    EmVsContainer();
    virtual void Uninstantiate() {}  // [0]
    virtual ~EmVsContainer();        // [1]

    static EmVsContainer* GetInstance();
    static EmVsContainer* Instantiate(const char* file, int line, const char* name);

    void Initialize();
    void Finalize();
    EmResult CreateAddShader(const EMB_HEADER* header, unsigned int size);
    void CreateDefaultShader();
    void Release();
    void ReleaseUser();
    int GetIndex(const char* name) const;
    void ApplyVertexShader(EmDrawContext* context, int index);

#ifdef XGCORE_EXPORTS
    EmShaderPtrArray<EmVertexShader> m_shaders;  // 0x08
    EmShaderPtrArray<void> m_buffers;            // 0x18  copies of the loaded .emb files
    unsigned int m_user_start;                   // 0x28
#endif
};

class XGCORE_API EmPsContainer {
public:
    EmPsContainer();
    virtual void Uninstantiate() {}  // [0]
    virtual ~EmPsContainer();        // [1]

    static EmPsContainer* GetInstance();
    static EmPsContainer* Instantiate(const char* file, int line, const char* name);

    void Initialize();
    void Finalize();
    EmResult CreateAddShader(const EMB_HEADER* header, unsigned int size);
    void CreateDefaultShader();
    void Release();
    void ReleaseUser();
    int GetIndex(const char* name) const;
    void ApplyPixelShader(EmDrawContext* context, int index);

#ifdef XGCORE_EXPORTS
    EmShaderPtrArray<EmPixelShader> m_shaders;  // 0x08
    EmShaderPtrArray<void> m_buffers;           // 0x18
    unsigned int m_user_start;                  // 0x28
#endif
};

// The compute shaders, looked up by name.
class XGCORE_API EmCsContainer {
public:
    static EmCsContainer* GetInstance();
    int GetIndex(const char* name) const;
#ifdef XGCORE_EXPORTS
    EmCsContainer();
    virtual void Uninstantiate() {}  // [0]
    virtual ~EmCsContainer();        // [1]

    static EmCsContainer* Instantiate(const char* file, int line, const char* name);

    void Initialize();
    EmResult CreateAddShader(const EMB_HEADER* header, unsigned int size);
    void Release();
    void ReleaseUser();
    void ApplyComputeShader(EmDrawContext* context, int index);

    EmShaderPtrArray<EmComputeShader> m_shaders;  // 0x08
    EmShaderPtrArray<void> m_buffers;             // 0x18
    unsigned int m_user_start;                    // 0x28
#endif
};

}  // namespace Eva
}  // namespace XG
