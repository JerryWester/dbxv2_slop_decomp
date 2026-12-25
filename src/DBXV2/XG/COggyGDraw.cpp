#include <d3d11.h>

#include "Afx/IFramework.h"
#include "GE/CaptureUtil.h"
#include "GE/Device.h"
#include "XG/COggyGDraw.h"
#include "XG/ComPtr.h"
#include "XG/Heap.h"

extern "C" __declspec(dllimport) void IggyGDrawCleanup();

namespace XG {

// The drawing code that comes with the movie library, by address. It is not part
// of this project; the comments tell only what the calls here show.
void* sub_140038b40(ID3D11Device* device, ID3D11DeviceContext* context, int width, int height);  // starts it
void sub_140038b50();                                                                            // ends it
void sub_1400392d0();
void sub_140039370();
int sub_1400394a0(int kind, int handles, int bytes);  // sets a limit
void sub_140039760(void* color_view, void* depth_view, void* unused, int x, int y);
void sub_140039940();
void sub_140039960();
void sub_140039980(int kind, int* unknown1, int* handles, int* used, int* groups);
void sub_14001f580();  // empty

namespace {

enum {
    kGroupSize = 7,
    kMaxHandles0 = 10,
    kMaxHandles1 = 0x600,
    kMaxHandles2 = 4000,
};

OggyGDraw* s_instance;  // 0x14158dde0

}  // namespace

void sub_140791f90() {
    sub_140792020();
    s_instance = XG_NEW COggyGDraw();
}

void sub_140792020() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

void COggyGDraw::SetTarget(void* color_view, void* depth_view, int x, int y) {
    if (color_view == nullptr) {
        color_view = GE::Engine::GetInstance()->GetBackBuffer(0)->unk00;
        x = Afx::IFramework::GetInstance()->DoGetScreenInfo(0)->viewport_x;
        y = Afx::IFramework::GetInstance()->DoGetScreenInfo(0)->viewport_y;
    }
    if (depth_view == nullptr) {
        depth_view = GE::Engine::GetInstance()->vf22(0)->unk08;
    }
    Target& target = m_target;
    target.x = x;
    target.y = y;
    target.color_view = color_view;
    target.depth_view = depth_view;
    ResetTileOrigin();
}

void COggyGDraw::ResetTarget() { SetTarget(nullptr, nullptr, 0, 0); }

void COggyGDraw::vf11() { sub_140039940(); }

void COggyGDraw::vf12() { sub_140039960(); }

void COggyGDraw::vf13() { sub_1400392d0(); }

void COggyGDraw::Destroy() {
    if (m_functions != nullptr) {
        IggyGDrawCleanup();
        sub_140038b50();
        m_functions = nullptr;
    }
    memset(&m_target, 0, sizeof(m_target));
}

OggyGDraw* sub_1407921b0() {
    if (s_instance == nullptr) {
        sub_140791f90();
    }
    return s_instance;
}

void COggyGDraw::GetStats(OggyGDrawStats* stats) {
    stats->limits[0].used = 0;
    stats->limits[0].used_handles = 0;
    stats->limits[0].unknown0c = 0;
    stats->limits[1].used = 0;
    stats->limits[1].used_handles = 0;
    stats->limits[1].unknown0c = 0;
    stats->limits[2].used = 0;
    stats->limits[2].used_handles = 0;
    stats->limits[2].unknown0c = 0;
    for (int i = 0; i < kGroupSize; ++i) {
        stats->groups[0].first[i] = 0;
        stats->groups[0].second[i] = 0;
        stats->groups[1].first[i] = 0;
        stats->groups[1].second[i] = 0;
        stats->groups[2].first[i] = 0;
        stats->groups[2].second[i] = 0;
    }
    stats->limits[0].max_handles = kMaxHandles0;
    stats->limits[1].max_handles = kMaxHandles1;
    stats->limits[2].max_handles = kMaxHandles2;

    int unknown0 = 0;
    int handles0 = 0;
    int used0 = 0;
    int unknown1 = 0;
    int handles1 = 0;
    int used1 = 0;
    int unknown2 = 0;
    int handles2 = 0;
    int used2 = 0;
    OggyGDrawStats::Group group0;
    OggyGDrawStats::Group group1;
    OggyGDrawStats::Group group2;
    sub_140039980(0, &unknown0, &handles0, &used0, group0.first);
    sub_140039980(1, &unknown1, &handles1, &used1, group1.first);
    sub_140039980(2, &unknown2, &handles2, &used2, group2.first);
    stats->limits[0].used = used0;
    stats->limits[0].used_handles = handles0;
    stats->limits[0].unknown0c = unknown0;
    stats->limits[1].used = used1;
    stats->limits[1].used_handles = handles1;
    stats->limits[1].unknown0c = unknown1;
    stats->limits[2].used = used2;
    stats->limits[2].used_handles = handles2;
    stats->limits[2].unknown0c = unknown2;
    for (size_t i = 0; i < kGroupSize; ++i) {
        const int index = static_cast<int>(i);
        stats->groups[0].first[index] = group0.first[i];
        stats->groups[0].second[index] = group0.second[i];
        stats->groups[1].first[index] = group1.first[i];
        stats->groups[1].second[index] = group1.second[i];
        stats->groups[2].first[index] = group2.first[i];
        stats->groups[2].second[index] = group2.second[i];
    }
}

void COggyGDraw::Create() {
    Destroy();
    ComPtr<ID3D11Device> device(GE::Engine::GetInstance()->GetContext()->device);
    ComPtr<ID3D11DeviceContext> context(GE::Engine::GetInstance()->GetContext()->context);
    m_functions = sub_140038b40(device.Get(), context.Get(), 0, 0);
    sub_1400394a0(0, kMaxHandles0, 0x6000000);
    sub_1400394a0(1, kMaxHandles1, 0x1000000);
    sub_1400394a0(2, kMaxHandles2, 0x800000);
    sub_1400394a0(3, 1, 0x200000);
}

int COggyGDraw::IsTargetChanged(void* color_view, void* depth_view, int x, int y) {
    if (color_view == nullptr) {
        color_view = GE::Engine::GetInstance()->GetBackBuffer(0)->unk00;
        x = Afx::IFramework::GetInstance()->DoGetScreenInfo(0)->viewport_x;
        y = Afx::IFramework::GetInstance()->DoGetScreenInfo(0)->viewport_y;
    }
    if (depth_view == nullptr) {
        depth_view = GE::Engine::GetInstance()->vf22(0)->unk08;
    }
    return color_view != GetColorView() || depth_view != GetDepthView() || x != GetX() || y != GetY();
}

int COggyGDraw::vf16() {
    sub_14001f580();
    return 1;
}

void COggyGDraw::vf15() { sub_140039370(); }

void COggyGDraw::ResetTileOrigin() { SetTileOrigin(m_target.x, m_target.y); }

void COggyGDraw::SetTileOrigin(int x, int y) { sub_140039760(m_target.color_view, m_target.depth_view, nullptr, x, y); }

void* COggyGDraw::GetFunctions() { return m_functions; }

void COggyGDraw::vf03() {}

void* COggyGDraw::GetColorView() { return m_target.color_view; }

void* COggyGDraw::GetDepthView() { return m_target.depth_view; }

int COggyGDraw::GetX() { return m_target.x; }

int COggyGDraw::GetY() { return m_target.y; }

void COggyGDraw::vf14() {}

}  // namespace XG
