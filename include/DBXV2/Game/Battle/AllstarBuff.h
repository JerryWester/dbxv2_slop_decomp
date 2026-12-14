#pragma once

namespace XG { namespace Game { namespace Battle {

// Partial interface of the RTTI-named base of AllstarAddBuff/AllstarMulBuff.
// Their deleting destructor is in slot 0. Extent, fields and the other two
// virtual signatures remain unknown. Use only through pointers, not allocation.
class AllstarBuff {
public:
    virtual ~AllstarBuff();
};

} } }
