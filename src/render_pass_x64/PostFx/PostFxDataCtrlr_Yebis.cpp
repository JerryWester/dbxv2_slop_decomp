// The elements the post effect pass hands to YEBIS, in three buffers used in turn.
#include "PostFx/PostFxState.h"
#include <cstring>

namespace XG {
namespace PostFx {

inline int PostFxDataCtrlr_Yebis::resize(int index, int num, int discard) {
    PostFxData_Yebis* data = XG_NEW PostFxData_Yebis[num];
    if (!data) return 0;
    if (discard) {
        if (m_buffers[index]) delete[] m_buffers[index];
        m_buffers[index] = data;
        m_capacity[index] = num;
    } else {
        memcpy(data, m_buffers[index], (m_capacity[index] < num ? m_capacity[index] : num) * sizeof(PostFxData_Yebis));
        if (m_buffers[index]) delete[] m_buffers[index];
        m_buffers[index] = data;
        m_capacity[index] = num;
    }
    return 1;
}

int PostFxDataCtrlr_Yebis::append(const PostFxData_Yebis* data, int num) {
    int end = m_num + num;
    int capacity = m_capacity[m_index];
    if (capacity < end) end = capacity;
    int added = end - m_num;
    memcpy(&m_buffers[m_index][m_num], data, added * sizeof(PostFxData_Yebis));
    setNum(end);
    return added;
}

PostFxDataCtrlr_Yebis::PostFxDataCtrlr_Yebis() : m_index(0), m_max(0), m_num(0) {
    for (int i = 0; i < BUFFER_NUM; ++i) {
        m_buffers[i] = nullptr;
        m_capacity[i] = 0;
    }
    for (int i = 0; i < BUFFER_NUM; ++i) resize(i, DEFAULT_CAPACITY, 1);
    setMax(DEFAULT_CAPACITY);
    setNum(0);
}

inline PostFxDataCtrlr_Yebis::~PostFxDataCtrlr_Yebis() {
    {
        MonitorLock lock(m_monitor);
        setNum(0);
    }
    for (int i = 0; i < BUFFER_NUM; ++i) {
        XG_SAFE_DELETE_ARRAY(m_buffers[i]);
        m_capacity[i] = 0;
    }
    setMax(0);
    setNum(0);
}

void PostFxDataCtrlr_Yebis::SetCapacity(int num) {
    MonitorLock lock(m_monitor);
    if (m_capacity[m_index] != num) resize(m_index, num, 0);
    setMax(m_capacity[m_index]);
    setNum(m_num < num ? m_num : num);
}

void PostFxDataCtrlr_Yebis::Clear() {
    MonitorLock lock(m_monitor);
    setNum(0);
}

void PostFxDataCtrlr_Yebis::Swap(PostFxDataList_Yebis* out) {
    MonitorLock lock(m_monitor);
    if (!out) return;
    if (m_num <= 0) {
        out->data = nullptr;
        out->num = 0;
        return;
    }
    out->data = m_buffers[m_index];
    out->num = m_num;
    ++m_index;
    if (m_index >= BUFFER_NUM) m_index = 0;
    const int capacity = m_capacity[m_index];
    if (capacity != m_max) {
        resize(m_index, m_max, 1);
        setMax(m_capacity[m_index]);
    }
    setNum(0);
}

int PostFxDataCtrlr_Yebis::GetCapacity() {
    MonitorLock lock(m_monitor);
    return m_max;
}

int PostFxDataCtrlr_Yebis::Add(const PostFxData_Yebis& data) {
    MonitorLock lock(m_monitor);
    return append(&data, 1) > 0;
}

int PostFxDataCtrlr_Yebis::AddArray(const PostFxData_Yebis* data, int num) {
    MonitorLock lock(m_monitor);
    return append(data, num);
}

void PostFxDataCtrlr_Yebis::Set(const PostFxData_Yebis* data, int num) {
    MonitorLock lock(m_monitor);
    Clear();
    append(data, num);
}

}  // namespace PostFx
}  // namespace XG
