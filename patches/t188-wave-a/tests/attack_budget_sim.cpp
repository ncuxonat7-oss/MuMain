// Симуляция бюджета спрайтов эффекта атаки: 16 якорей PR 127, быстрые повторы Death Stab, wheel, обычный удар.
// g++ -std=c++20 -w -I../src attack_budget_sim.cpp -o sim && ./sim  — ожидается maxTotal<=10 и эффект почти в каждом кадре.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <span>
#include <array>
#include <cmath>

#define MAX_MESH 50
#define MAX_VERTICES 15000
typedef float vec3_t[3];
#define VectorCopy(a,b) ((b)[0]=(a)[0],(b)[1]=(a)[1],(b)[2]=(a)[2])
inline void Vector(float a,float b,float c,float* o){o[0]=a;o[1]=b;o[2]=c;}
vec3_t VertexTransform[MAX_MESH][MAX_VERTICES];
double WorldTime;
struct Vertex_t{short Node; vec3_t Position;};
struct TexCoord_t{float TexCoordU,TexCoordV;};
struct Triangle_t{int Polygon; short VertexIndex[4]; short TexCoordIndex[4];};
struct Mesh_t{int NumVertices,NumTriangles; Vertex_t* Vertices; Triangle_t* Triangles; TexCoord_t* TexCoords;};
struct Bone_t{char Name[32];};
struct OBJECT{float Alpha; int Type; int CurrentAction; float AnimationFrame;};
struct BMD{int NumMeshs,NumBones; Mesh_t* Meshs; Bone_t* Bones; void EnsureCpuVertices(int) const{}
 void TransformByObjectBone(float* o,OBJECT*,int i,float* r=nullptr){o[0]=i;o[1]=0;o[2]=100+i;} void TransformPosition(float(*)[4],float* p,float* o,bool){o[0]=p[0];o[1]=p[1];o[2]=p[2];} };
BMD Models[10];
struct PART_t{int Level;};
struct CHARACTER{OBJECT Object; PART_t Weapon[2]; int Class;};
struct CM{int GetBaseClass(int){return 1;}} gCharacterManager;
enum{CLASS_KNIGHT=1, MODEL_SWORD=100, RENDER_TEXTURE=2, BITMAP_LIGHT=5, eBuff_Cloaking=3,
 PLAYER_ATTACK_SKILL_WHEEL=60, PLAYER_ATTACK_DEATHSTAB=61, PLAYER_ATTACK_SWORD_RIGHT1=40, PLAYER_ATTACK_TWO_HAND_SWORD3=50};
bool g_isCharacterBuff(OBJECT*,int){return false;}
int g_sprites=0; int CreateSprite(int, float*, float, float*, OBJECT*, float r=0.f, int s=0){return ++g_sprites;}
struct Opt{bool GetRenderAllEffects(){return true;}}; Opt opt; Opt* g_pOption=&opt;
namespace EquilibriumWeaponGrade{ bool InPlayerPass(CHARACTER*){return true;} }
namespace Equilibrium::WeaponFx{ enum class BoneKind{None,Glow,Accent,Flare}; enum class Series{None,Mantra,Equilibrium}; struct Palette{float fx[3],mask[3],maskAlt[3],accent[3];}; Series SeriesOf(int){return Series::Mantra;} inline Palette pal{}; const Palette& PaletteOf(Series){return pal;} struct BoneInfo{int index;BoneKind kind;}; struct ModelInfo{std::vector<BoneInfo> bones;}; inline ModelInfo mi; const ModelInfo& InfoOf(BMD*){return mi;} void EmitBoneEffects(BMD*,float(*)[3][4],int,OBJECT*){ ::g_sprites+=16; }}
void BindTexture(int){} void EnableAlphaBlend(){} void EnableAlphaBlend3(){}
namespace mu{ struct Vertex3D{float x,y,z,nx,ny,nz,u,v; std::uint32_t color;};
 enum class BlendMode; struct R{void RenderTriangles(std::span<const Vertex3D>,std::uint32_t){} void SetBlendMode(BlendMode){}}; inline R rr; R& GetRenderer(){return rr;}
 inline std::uint32_t PackABGR(float,float,float,float){return 0;} enum class BlendMode{Alpha,Additive}; }
namespace Render::Items::EquilibriumTurquoiseDev{ inline constexpr std::array<double,3> Turquoise={.1,.5,.6}; inline constexpr double CommonPulseSpeed=.0018;}
typedef unsigned GLuint;
namespace EqSet179{ namespace { struct DrawBinding188{int mesh; GLuint texture;}; bool ArmorKey188(int){return true;} }
#include "EqSet188WaveA.inl"
}
#include "EqAttack188.inl"
void Hook2(BMD* b,float (*bt)[3][4],int type,CHARACTER* c,PART_t* f,int rt){ Attack188::EmitAnchors(b,bt,type,&c->Object,c,f,rt);}
void Hook(BMD* b,float (*bt)[3][4],int type,CHARACTER* c,PART_t* f,int rt){ Attack188::Emit(b,bt,type,c,f,rt); }

int main(){
  setenv("EQUILIBRIUM_T188_TRACE","1",1);
  for(int i=0;i<16;++i) Equilibrium::WeaponFx::mi.bones.push_back({i,Equilibrium::WeaponFx::BoneKind::Glow});
  static Bone_t bones[5]={{"Bip01 Spine2"},{"Bip01 R UpperArm"},{"Bip01 R Forearm"},{"Bip01 R Hand"},{"x"}};
  Models[0].NumBones=5; Models[0].Bones=bones;
  static Vertex_t v[2]={{0,{0,0,-5}},{0,{0,0,90}}}; static Mesh_t m{2,0,v,nullptr,nullptr};
  BMD sword{1,0,&m,nullptr};
  CHARACTER c{}; c.Object.Alpha=1; c.Object.Type=0; c.Weapon[0].Level=15;
  float bt[1][3][4]{};
  int maxTotal=0, framesDrawn=0, ours=0;
  int actions[]={PLAYER_ATTACK_DEATHSTAB,PLAYER_ATTACK_SKILL_WHEEL,PLAYER_ATTACK_SWORD_RIGHT1};
  for(int a:actions){
    c.Object.CurrentAction=a;
    for(int fr=0;fr<60;++fr){
      WorldTime+=16; c.Object.AnimationFrame=(fr%3)*1.f; // быстрые повторы: каждые 3 кадра новый каст
      g_sprites=0;
      Hook2(&sword,bt,MODEL_SWORD+41,&c,&c.Weapon[0],RENDER_TEXTURE);
      int g=g_sprites;
      Hook(&sword,bt,MODEL_SWORD+41,&c,&c.Weapon[0],RENDER_TEXTURE);
      if(g_sprites>g){maxTotal=std::max(maxTotal,g_sprites);framesDrawn++; ours+=g_sprites-g;}
    }
  }
  c.Object.CurrentAction=0; WorldTime+=2000; g_sprites=0; Hook2(&sword,bt,MODEL_SWORD+41,&c,&c.Weapon[0],RENDER_TEXTURE);
  std::printf("maxTotal=%d framesDrawn=%d/180 ours=%d idleGlow=%d\n",maxTotal,framesDrawn,ours,g_sprites);
  return (maxTotal<=10 && framesDrawn>150)?0:1;
}
