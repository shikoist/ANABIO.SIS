// mesh.h
#ifndef MESH_H
#define MESH_H

#include "primitiv.h"   // GrVertex, MAX_CUBE_VERTICES, and so on

extern int triangles_drawn;
extern int nan_count;
extern int skip_area_count;
extern int skip_area_count2;
extern int skip_oow_count;
extern int skip_degenerated_count; // счётчик вырожденных треугольников
extern int skip_skinny_count;    // слишком тощий
extern int skip_bounds_count;    // огромные координаты вершин
extern int skip_uv_count;        // огромные UV

typedef struct {
    int num_vertices;
    int num_faces;
    int num_texture_coordinates;
    int num_normals;
    
    int* indices_vertices;
    int* indices_texture_coordinates;
    int* indices_normals;
    
    GrVertex* grVertices;
    float* normals;
    float* vertex_normals;
    float* texture_coordinates;

    /* MD2 animation data (NULL for OBJ meshes) */
    int md2_num_frames;
    int md2_framesize;          /* bytes per frame in the file */
    int md2_base_vertices;      /* unique packed vertices per frame */
    short* md2_tri_verts;       /* num_faces * 3, indices into base vertices */
    unsigned char* md2_frames;  /* md2_num_frames * md2_framesize bytes */
    float md2_norm[4];          /* center x,y,z + scale factor */
} Mesh;

float eval_plane_value(GrVertex v, float* plane);
int ClipTriangleByPlaneOld(GrVertex* output, GrVertex* v1, GrVertex* v2, GrVertex* v3, float* plane, int max_output_vertices);
int ClipPolygonByPlane(GrVertex* output, GrVertex* input, int num_verts, float* plane, int max_output);
void ExtractFrustumPlanes(FrustumPlanes* planes, float* proj_matrix);
int ClipTriangleByFrustum(GrVertex* output, GrVertex* v1, GrVertex* v2, GrVertex* v3, FrustumPlanes* planes, int max_output_vertices);
void CopyVertex3D(GrVertex* dest, GrVertex* src);
void InterpolateVertex3D(GrVertex* out, GrVertex* v1, GrVertex* v2, float t);
Mesh* LoadMeshFromOBJ(const char* filename);
Mesh* LoadMeshFromMD2(const char* filename);
void SetMeshFrame(Mesh* mesh, int frame_a, int frame_b, float t);
int  MeshGetNumFrames(Mesh* mesh);
void UnloadMesh(Mesh* mesh);
void DrawMesh(Mesh* mesh, Texture *texture, float pos_x, float pos_y, float pos_z, float rot_x, float rot_y, float rot_z, float scale_x, float scale_y, float scale_z);

#endif
