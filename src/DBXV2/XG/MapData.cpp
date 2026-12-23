// Loading of a map file (#FMP): makes the references of all records relative.
#include "XG/MapData.h"

namespace XG {
namespace {
// GUESS: the union; the game compares with the constants in memory.
union Magic {
    char text[8];
    int value;
};
const Magic kMagicResolved = {"!FMP"};
const Magic kMagic = {"#FMP"};
}  // namespace

void MapDataShape::Resolve(MapData* file) {
    Relocate(m_name, file);
    Relocate(m_meshes, file);
    Relocate(m_names, file);
    if (m_names) {
        MapDataShapeNames* names = Get<MapDataShapeNames>(m_names);
        const int num = names->m_num;
        for (int i = 0; i < num; ++i) {
            names->Relocate(names->m_names[i].m_name, file);
        }
    }
    const int mesh_num = m_mesh_num;
    if (mesh_num > 0) {
        MapDataMesh* mesh = Get<MapDataMesh>(m_meshes);
        for (int i = 0; i < mesh_num; ++i, ++mesh) {
            mesh->Relocate(mesh->m_vertices, file);
            const int count = mesh->m_num;
            if (count > 0) {
                MapDataVertices* vertices = mesh->Get<MapDataVertices>(mesh->m_vertices);
                for (int j = 0; j < count; ++j, ++vertices) {
                    vertices->Relocate(vertices->m_offset04, file);
                    vertices->Relocate(vertices->m_offset14, file);
                    vertices->Relocate(vertices->m_offset0c, file);
                }
            }
        }
    }
}

void MapData::Resolve() {
    if (m_magic == kMagicResolved.value) return;
    if (m_magic != kMagic.value) return;
    if (m_flags & kFlag_08) return;
    if ((m_version & 0xffff00) != 0x20900) return;
    const int material_num = m_material_num;
    if (material_num > 0) {
        MapDataMaterial* material = Get<MapDataMaterial>(m_materials);
        for (int i = 0; i < material_num; ++i, ++material) material->Relocate(material->m_name, this);
    }
    const int properties_num = m_motion_properties_num;
    if (properties_num > 0) {
        MapDataMotionProperties* properties = Get<MapDataMotionProperties>(m_motion_properties);
        for (int i = 0; i < properties_num; ++i, ++properties) properties->Relocate(properties->m_name, this);
    }
    const int list_num = m_list_num;
    if (list_num > 0) {
        MapObjectList* list = Get<MapObjectList>(m_lists);
        for (int i = 0; i < list_num; ++i, ++list) {
            list->Relocate(list->m_name, this);
            list->Relocate(list->m_objects, this);
        }
    }
    const int shape_group_num = m_shape_group_num;
    if (shape_group_num > 0) {
        MapDataShapeGroup* group = Get<MapDataShapeGroup>(m_shape_groups);
        for (int i = 0; i < shape_group_num; ++i, ++group) {
            group->Relocate(group->m_name, this);
            group->Relocate(group->m_shapes, this);
            const int count = group->m_num;
            if (count > 0) {
                MapDataShape* shape = group->Get<MapDataShape>(group->m_shapes);
                for (int j = 0; j < count; ++j, ++shape) shape->Resolve(this);
            }
        }
    }
    const int object_num = m_object_num;
    if (object_num > 0) {
        MapDataObject* object = Get<MapDataObject>(m_objects);
        for (int i = 0; i < object_num; ++i, ++object) object->Resolve(this);
    }
    const int motion_num = m_motion_num;
    if (motion_num > 0) {
        MotionRef* motion = Get<MotionRef>(m_motions);
        for (int i = 0; i < motion_num; ++i, ++motion) Get<MapDataMotion>(motion->m_offset)->Resolve(this);
    }
    *reinterpret_cast<char*>(&m_magic) = '!';
}

void MapDataMotion::Resolve(MapData* file) {
    Relocate(m_nodes, file);
    Relocate(m_clips, file);
    const int node_num = m_node_num;
    if (node_num > 0) {
        Node* node = Get<Node>(m_nodes);
        for (int i = 0; i < node_num; ++i, ++node) node->Relocate(node->m_name, file);
    }
    const int clip_num = m_clip_num;
    if (clip_num > 0) {
        MapDataClip* clip = Get<MapDataClip>(m_clips);
        for (int i = 0; i < clip_num; ++i, ++clip) {
            if (!clip->m_tracks) continue;
            clip->Relocate(clip->m_tracks, file);
            MapDataTrack* track = clip->Get<MapDataTrack>(clip->m_tracks);
            for (int j = 0; j < node_num; ++j, ++track) {
                if (!track->m_curves) continue;
                track->Relocate(track->m_curves, file);
                MapDataCurve* curve = track->Get<MapDataCurve>(track->m_curves);
                int num = 6;
                if (track->m_flags & MapDataTrack::kFlag_NoFirst) num = 3;
                if (track->m_flags & MapDataTrack::kFlag_NoSecond) num -= 3;
                for (int k = 0; k < num; ++k) curve[k].Relocate(curve[k].m_keys, file);
            }
        }
    }
}

void MapDataObject::Resolve(MapData* file) {
    Relocate(m_name, file);
    Relocate(m_bodies, file);
    Relocate(m_properties, file);
    Relocate(m_parts, file);
    Relocate(m_tree, file);
    if (m_index0a >= 0) {
        if (m_shape_group != -1) {
            const MapDataShapeGroup* group = &file->Get<MapDataShapeGroup>(file->m_shape_groups)[m_shape_group];
            MapDataBody* body = Get<MapDataBody>(m_bodies);
            const int num = group->m_num;
            for (int i = 0; i < num; ++i, ++body) {
                body->Relocate(body->m_offset04, file);
                body->Relocate(body->m_offset08, file);
                body->Relocate(body->m_offset0c, file);
                body->Relocate(body->m_properties, file);
                if (body->m_properties) body->Get<MapDataProperties>(body->m_properties)->Resolve(file);
            }
        }
        if (m_properties) Get<MapDataProperties>(m_properties)->Resolve(file);
        const int part_num = m_part_num;
        if (part_num > 0) {
            MapDataPart* part = Get<MapDataPart>(m_parts);
            for (int i = 0; i < part_num; ++i, ++part) {
                part->Relocate(part->m_model, file);
                if (part->m_model) {
                    MapDataModel* model = part->Get<MapDataModel>(part->m_model);
                    model->Relocate(model->m_name, file);
                    if (model->m_num > 1) {
                        model->Relocate(model->m_offset30, file);
                        model->Relocate(model->m_offset0c, file);
                        model->Relocate(model->m_offset14, file);
                    }
                }
            }
        }
    }
    if (m_tree) Get<MapDataTree>(m_tree)->Resolve(file);
}

void MapDataProperties::Resolve(MapData* file) {
    Relocate(m_name, file);
    Relocate(m_groups, file);
    const int num = m_num;
    if (num > 0) {
        MapDataValueGroup* group = Get<MapDataValueGroup>(m_groups);
        for (int i = 0; i < num; ++i, ++group) {
            group->Relocate(group->m_name, file);
            group->Relocate(group->m_values, file);
            const int count = group->m_num;
            if (count > 0) {
                MapDataValue* value = group->Get<MapDataValue>(group->m_values);
                for (int j = 0; j < count; ++j, ++value) {
                    value->Relocate(value->m_name, file);
                    value->Relocate(value->m_text, file);
                }
            }
        }
    }
}

}  // namespace XG
