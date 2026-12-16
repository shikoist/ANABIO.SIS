#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "glide.h"
#include "MESH.H"
#include "CAMERA.H"
#include "TEXTURE.H"
#include "TEXT.H"
#include "KEYBOARD.H"
#include "SOUND.H"
#include "MAIN.H"
#include "LIGHT.H"

#include "GAME_ART.H"

Texture yolkaTexture;
Texture horseTexture;

Mesh* yolkaMesh;
Mesh* horseMesh;

Sound yolkaMusic;

int game_art_start() {

   yolkaTexture.tmu = 0;
   horseTexture.tmu = 0;
   
   if (load_wav("MUSIC/XMAS.WAV", &yolkaMusic) != 0) return -1;

   //mixer_play_sound_ex(-1, &yolkaMusic, 1, 0);

   // if (LoadTextureFrom3DF("MODELS\\YOLKA.3DF", &yolkaTexture) != 0) {
   //    printf("Error loading %s\n", yolkaTexture.filename);
   //    return -1;
   // }
   if (LoadTextureFromPCX("MODELS\\YOLKA.PCX", &yolkaTexture) != 0) {
      printf("Error loading %s\n", yolkaTexture.filename);
      return -1;
   }

   // {
   //    Texture t3df, tpcx;

   //    memset(&t3df, 0, sizeof(t3df));
   //    memset(&tpcx, 0, sizeof(tpcx));
   //    t3df.tmu = 0;
   //    tpcx.tmu = 0;

   //    LoadTextureFrom3DF("MODELS\\YOLKA.3DF", &t3df);
   //    LoadTextureFromPCX("MODELS\\YOLKA.PCX", &tpcx);

   //    printf("[DIAG] 3DF: lod %d..%d aspect %d fmt 0x%X addr %u mem %u w %u h %u\n",
   //        t3df.grTexInfo.smallLod, t3df.grTexInfo.largeLod,
   //        t3df.grTexInfo.aspectRatio, t3df.grTexInfo.format,
   //        t3df.baseAddr, t3df.mem_required, t3df.width, t3df.height);
   //    printf("[DIAG] PCX: lod %d..%d aspect %d fmt 0x%X addr %u mem %u w %u h %u\n",
   //        tpcx.grTexInfo.smallLod, tpcx.grTexInfo.largeLod,
   //        tpcx.grTexInfo.aspectRatio, tpcx.grTexInfo.format,
   //        tpcx.baseAddr, tpcx.mem_required, tpcx.width, tpcx.height);

   //    /* Пока рисуем проверенной 3DF-структурой — как контроль */
   //    yolkaTexture = t3df;
   // }

   if (LoadTextureFromPCX("MODELS\\horse.pcx", &horseTexture) != 0) {
      printf("Error loading %s\n", horseTexture.filename);
      return -1;
   }

   // Try to load model
   yolkaMesh = LoadMeshFromOBJ("MODELS\\YOLKA.OBJ");
   if (!yolkaMesh) {
      printf("Failed to load mesh %s\n", "YOLKA.OBJ");
      return -1;
   }
   horseMesh = LoadMeshFromMD2("MODELS\\horse.md2");
   if (!horseMesh) {
      printf("Failed to load mesh %s\n", "horse.md2");
      return -1;
   }

   SetupCamera(
      0.0f, 2.0f, -4.0f, // position: x left or right, y = height, z forward or back
      10.0f, 0.0f, 0.0f,  // rotation
      90.0f, 4.0f/3.0f, // FOV, aspect
      2.0f, 100.0f); // near_clip, far_clip

   init_lights();

   /* One directed source — top-right-front. */
   lights[0].x = 0; lights[0].y = 0; lights[0].z = 0;   /* ignored */
   
   // This way light looks down
   lights[0].nx = 0.4f; lights[0].ny = 0.8f; lights[0].nz = 0.4f;   /* direction */
   
   lights[0].r = 1.0f; lights[0].g = 1.0f; lights[0].b = 1.0f;
   lights[0].intensity = 1.0f;
   lights[0].range = -1.0f;   /* directional */
   lights[0].enabled = 1;
   num_lights = 1;

   ambient_r = 0.15f;
   ambient_g = 0.15f;
   ambient_b = 0.15f;

   // ambient_r = 1.0f;
   // ambient_g = 1.0f;
   // ambient_b = 1.0f;


   return 1;
}

int game_art_update() {

   float angle = fmod(local_time * 60.0f, 360.0f);   // в градусах, [0, 360)

   if (key_states[KEY_ESCAPE]) return -2; // ESC
   


   // Load game 01
   if (key_states[KEY_1] == 1 && key_states_prev[KEY_1] == 0) {
      
      key_states_prev[KEY_1] = 1;
   }
   if (key_states[KEY_1] == 0) {
      key_states_prev[KEY_1] = 0;
   }

   // Test sound 2 (door opened)
   if (key_states[KEY_2] == 1 && key_states_prev[KEY_2] == 0) {
      
      key_states_prev[KEY_2] = 1;
   }
   if (key_states[KEY_2] == 0) {
      key_states_prev[KEY_2] = 0;
   }

   // Test sound 3 (explosion occurred)
   if (key_states[KEY_3] == 1 && key_states_prev[KEY_3] == 0) {
      
      key_states_prev[KEY_3] = 1;
   }
   if (key_states[KEY_3] == 0) {
      key_states_prev[KEY_3] = 0;
   }



//   RotateCameraAroundPos(0, 2.5f, 0, 6.0f, local_time * 20);
   //RotateCameraAroundPos(0, 2.5f, 0, 6.0f, 0.0f);   // фиксированный угол   
   //RotateCameraAroundPos(0, 2.5f, 0, 6.0f, angle);
   

   // Update view and proj matrix
   // with new camera movement and rotation data
   UpdateMatricesViewProj();

   // {
   //    static FILE* diag = NULL;
   //    if (!diag) diag = fopen("DIAG.TXT", "w");
   //    fprintf(diag, "%.3f pos(%.4f %.4f %.4f) yaw %.4f pitch %.4f tris %d\n",
   //             local_time,
   //             camera.pos_x, camera.pos_y, camera.pos_z,
   //             camera.yaw, camera.pitch,
   //             triangles_drawn);
   //    fflush(diag);
   // }

   update_lights(); 

   DrawMesh(yolkaMesh, &yolkaTexture, 0, 0, 3, 0, local_time * 30, 0, 1, 1, 1);

   /* MD2 animation: 10 fps, interpolated, looping */
   if (horseMesh->md2_num_frames > 1) {
      float anim_fps = 10.0f;
      float ft = fmod(local_time * anim_fps, (float)horseMesh->md2_num_frames);
      int fa = (int)ft;
      int fb = (fa + 1) % horseMesh->md2_num_frames;
      float t = ft - (float)fa;

      //SetMeshFrame(horseMesh, fa, fb, t);
   }
   DrawMesh(horseMesh, &horseTexture, 0, 0, 0, 0, local_time * 30, 0, 1, 1, 1);
   
   return 1;
}

int game_art_clear() {
   int i;

   UnloadMesh(yolkaMesh);
   UnloadMesh(horseMesh);
   
   for (i = 0; i < MAX_STREAMS; i++) {
      mixer_stop(i);
      mixer_free_channel(i);
   }

   // More safer
   if (yolkaMusic.data)    { free(yolkaMusic.data); yolkaMusic.data = NULL; }
   
   return 1;
}
