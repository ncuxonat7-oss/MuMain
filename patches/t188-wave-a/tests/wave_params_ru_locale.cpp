// Проверка разбора EQUILIBRIUM_T188_WAVE на ru-RU (запятая — десятичный знак локали).
// Linux: localedef -i ru_RU -f UTF-8 /tmp/loc/ru_RU.UTF-8; g++ -std=c++20 wave_params_ru_locale.cpp -o t; LOCPATH=/tmp/loc ./t
#include <cstdio>
#include <clocale>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <span>
#include <array>
#define MAX_MESH 50
#define MAX_VERTICES 15000
typedef float vec3_t[3];
vec3_t VertexTransform[MAX_MESH][MAX_VERTICES];
struct TexCoord_t{float TexCoordU,TexCoordV;};
struct Triangle_t{int Polygon; short VertexIndex[4]; short TexCoordIndex[4];};
struct Mesh_t{int NumVertices,NumTriangles; Triangle_t* Triangles; TexCoord_t* TexCoords;};
struct BMD{int NumMeshs; Mesh_t* Meshs; void EnsureCpuVertices(int) const{}};
void BindTexture(int){} void EnableAlphaBlend(){} void EnableAlphaBlend3(){}
namespace mu{ struct Vertex3D{float x,y,z,nx,ny,nz,u,v; std::uint32_t color;};
 struct R{void RenderTriangles(std::span<const Vertex3D>,std::uint32_t){}}; R r; R& GetRenderer(){return r;}
 inline std::uint32_t PackABGR(float,float,float,float){return 0;} }
namespace Render::Items::EquilibriumTurquoiseDev{ inline constexpr std::array<double,3> Turquoise={.1,.5,.6}; inline constexpr double CommonPulseSpeed=.0018;}
typedef unsigned GLuint;
namespace EqSet179{ namespace {
struct DrawBinding188{int mesh; GLuint texture;};
bool ArmorKey188(int){return true;}
#include "../src/EqSet188WaveA.inl"
}}
int main(){
  const char* loc=std::setlocale(LC_ALL,"ru_RU.UTF-8"); std::printf("locale=%s\n",loc?loc:"(none)");
  setenv("EQUILIBRIUM_T188_WAVE","5200,0.30,0.70,0.05,0.12,0.8,0.9",1);
  auto& p=EqSet179::WaveA188::Get();
  std::printf("%g %g %g %g %g %g %g\n",p.cycle,(double)p.from,(double)p.to,(double)p.sigArmor,(double)p.sigHelm,(double)p.eq,(double)p.mantra);
  double v[7]={}; int n=EqSet179::WaveA188::ParseList188("6000, .4 ,0.6,x,0.1",v,7);
  std::printf("n=%d %g %g %g %g %g\n",n,v[0],v[1],v[2],v[3],v[4]);
  bool ok=std::fabs(p.from-.30f)<1e-6&&std::fabs(p.mantra-.9f)<1e-6&&p.cycle==5200&&n==4;
  std::puts(ok?"PASS":"FAIL"); return ok?0:1;
}
