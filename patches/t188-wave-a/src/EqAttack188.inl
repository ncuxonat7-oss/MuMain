// T-188 · эффект атаки BK (Рома 12.12, после просмотра BK-Energy-A; поручение — Equilibrium-Claude #172).
// Только тестовый клиент. Только меч Mantra 0:41 и Equilibrium 0:29 на +15, в правой руке Dark/Blade Knight.
//  - Любой удар мечом: импульс от груди по плечу и перчатке в клинок, в ритме атаки.
//  - Twisting Slash (PLAYER_ATTACK_SKILL_WHEEL): затем короткая дуга по острию (след кончика клинка).
//  - Death Stab (PLAYER_ATTACK_DEATHSTAB): затем продольный след вдоль клинка при выпаде.
//  Mantra — тонкая золотая нить в бирюзовом ореоле; Equilibrium — холодная бирюза.
// Механика, навыки, чужие предметы и другие классы не меняются: только спрайты BITMAP_LIGHT на кадр.
// Бюджет: вместе со свечением якорей PR 127 не больше 10 спрайтов на оружие за кадр.
// Быстрые повторы Death Stab (MuMain #11): эффект идёт по времени от начала каста, а не по кадрам
// анимации — при высокой скорости атаки он не обрывается на 1–3 кадрах; повтор того же удара до конца
// эффекта его не сбрасывает, следующий цикл начинается со следующего каста после окончания.
//
// Подстройка без пересборки (числа через точку, разбор без локали):
//   EQUILIBRIUM_T188_ATTACK=0                          — эффект выключен
//   EQUILIBRIUM_T188_ATTACK=normalMs,wheelMs,stabMs,size  (по умолчанию 420,650,450,1.0)
//   EQUILIBRIUM_T188_TRACE=1 — в T188-r5-color.log: кости персонажа, бюджет, срабатывания.
namespace Attack188 {
struct Params { float normalMs=420.f, wheelMs=650.f, stabMs=450.f, size=1.f; bool on=true; };
inline const Params& Get()
{
    static const Params p=[]{
        Params r;
        const char* env=std::getenv("EQUILIBRIUM_T188_ATTACK");
        if(!env || !*env) return r;
        if(env[0]=='0' && env[1]==0){ r.on=false; return r; }
        double v[4]={r.normalMs,r.wheelMs,r.stabMs,r.size};
        EqSet179::WaveA188::ParseList188(env,v,4);
        if(v[0]>=100. && v[0]<=3000.) r.normalMs=static_cast<float>(v[0]);
        if(v[1]>=100. && v[1]<=3000.) r.wheelMs=static_cast<float>(v[1]);
        if(v[2]>=100. && v[2]<=3000.) r.stabMs=static_cast<float>(v[2]);
        if(v[3]>=.2 && v[3]<=3.) r.size=static_cast<float>(v[3]);
        return r;
    }();
    return p;
}
enum class Kind { None, Normal, Wheel, Stab };
inline Kind KindOf(int action)
{
    if(action==PLAYER_ATTACK_SKILL_WHEEL) return Kind::Wheel;
    if(action==PLAYER_ATTACK_DEATHSTAB) return Kind::Stab;
    if(action>=PLAYER_ATTACK_SWORD_RIGHT1 && action<=PLAYER_ATTACK_TWO_HAND_SWORD3) return Kind::Normal;
    return Kind::None;
}
inline void Trace(const char* text)
{
    static const bool enabled=std::getenv("EQUILIBRIUM_T188_TRACE")!=nullptr;
    static int lines=0;
    if(!enabled || lines>=40) return;
    ++lines;
    if(auto* f=std::fopen("T188-r5-color.log","a")){ std::fprintf(f,"attack %s\n",text); std::fclose(f); }
}
// Кости персонажа по именам (Bip01 Spine2 / R UpperArm / R Forearm / R Hand), один раз на модель.
struct Bones { int chest=-1, shoulder=-1, elbow=-1, hand=-1; bool ok=false; };
inline int FindBone(BMD* m,const char* const* names,int count)
{
    for(int n=0;n<count;++n)
        for(int i=0;i<m->NumBones;++i)
            if(m->Bones[i].Name[0] && std::strstr(m->Bones[i].Name,names[n])) return i;
    return -1;
}
inline const Bones& BonesOf(BMD* m)
{
    static std::unordered_map<const BMD*,Bones> cache;
    const auto it=cache.find(m);
    if(it!=cache.end()) return it->second;
    Bones r;
    if(m && m->Bones && m->NumBones>0){
        static const char* const chest[]={"Spine2","Spine1","Spine"};
        static const char* const shoulder[]={"R UpperArm","R Clavicle"};
        static const char* const elbow[]={"R Forearm"};
        static const char* const hand[]={"R Hand"};
        r.chest=FindBone(m,chest,3); r.shoulder=FindBone(m,shoulder,2);
        r.elbow=FindBone(m,elbow,1); r.hand=FindBone(m,hand,1);
        r.ok=r.chest>=0 && r.shoulder>=0 && r.elbow>=0 && r.hand>=0;
    }
    char line[160];
    std::snprintf(line,sizeof line,"bones chest=%d shoulder=%d elbow=%d hand=%d ok=%d",r.chest,r.shoulder,r.elbow,r.hand,r.ok?1:0);
    Trace(line);
    return cache.emplace(m,r).first->second;
}
// Клинок в локальных координатах кости 0 меча: длинная ось по вершинам; остриё — дальний от рукояти конец.
struct Blade { vec3_t base{}, tip{}; bool ok=false; };
inline const Blade& BladeOf(BMD* b)
{
    static std::unordered_map<const BMD*,Blade> cache;
    const auto it=cache.find(b);
    if(it!=cache.end()) return it->second;
    Blade r;
    float lo[3]={1e30f,1e30f,1e30f}, hi[3]={-1e30f,-1e30f,-1e30f};
    int n=0;
    for(int mi=0;b && mi<b->NumMeshs;++mi){
        const auto& m=b->Meshs[mi];
        for(int v=0;v<m.NumVertices;++v){
            if(m.Vertices[v].Node!=0) continue;
            for(int a=0;a<3;++a){ lo[a]=std::min(lo[a],m.Vertices[v].Position[a]); hi[a]=std::max(hi[a],m.Vertices[v].Position[a]); }
            ++n;
        }
    }
    if(n>0){
        int axis=0;
        for(int a=1;a<3;++a) if(hi[a]-lo[a]>hi[axis]-lo[axis]) axis=a;
        const bool tipHigh=std::fabs(hi[axis])>=std::fabs(lo[axis]);
        const float tipValue=tipHigh?hi[axis]:lo[axis], gripValue=tipHigh?lo[axis]:hi[axis];
        for(int a=0;a<3;++a){ r.tip[a]=0.f; r.base[a]=0.f; }
        r.tip[axis]=tipValue;
        r.base[axis]=gripValue+.25f*(tipValue-gripValue); // гарда ≈ четверть длины от рукояти
        r.ok=hi[axis]-lo[axis]>10.f;
    }
    char line[160];
    std::snprintf(line,sizeof line,"blade verts=%d tip=%d,%d,%d ok=%d",n,static_cast<int>(r.tip[0]),static_cast<int>(r.tip[1]),static_cast<int>(r.tip[2]),r.ok?1:0);
    Trace(line);
    return cache.emplace(b,r).first->second;
}
struct State { int action=-1; float frame=0.f; double start=-1e9, lastTip=-1e9; Kind kind=Kind::None; vec3_t tips[4]{}; int tipCount=0; double updated=-1.; };
inline State& StateOf(const CHARACTER* c)
{
    static std::unordered_map<const CHARACTER*,State> states;
    return states[c];
}
inline void Lerp3(const float* a,const float* b,float t,float* out)
{
    for(int i=0;i<3;++i) out[i]=a[i]+(b[i]-a[i])*t;
}
// Точка на ломаной path[0..n-1] на доле u длины.
inline void Along(const vec3_t* path,int n,float u,float* out)
{
    float len[8]{}, total=0.f;
    for(int i=0;i+1<n;++i){
        const float dx=path[i+1][0]-path[i][0], dy=path[i+1][1]-path[i][1], dz=path[i+1][2]-path[i][2];
        len[i]=std::sqrt(dx*dx+dy*dy+dz*dz); total+=len[i];
    }
    float d=std::clamp(u,0.f,1.f)*total;
    for(int i=0;i+1<n;++i){
        if(d<=len[i] || i+2==n){ Lerp3(path[i],path[i+1],len[i]>0.f?std::min(d/len[i],1.f):0.f,out); return; }
        d-=len[i];
    }
    VectorCopy(path[n-1],out);
}
inline int GlowSpritesPr127(BMD* b)
{
    if(!g_pOption || !g_pOption->GetRenderAllEffects()) return 0;
    // Ранняя версия PR 127 в базе r4: каждый якорь Glow/Accent — спрайт, Flare — спрайт на пике (считаем всегда).
    int anchors=0;
    for(const auto& bone:Equilibrium::WeaponFx::InfoOf(b).bones)
        anchors+=(bone.kind==Equilibrium::WeaponFx::BoneKind::Glow || bone.kind==Equilibrium::WeaponFx::BoneKind::Accent ||
                  bone.kind==Equilibrium::WeaponFx::BoneKind::Flare)?1:0;
    return anchors;
}
// Сколько спрайтов уже дала подсветка якорей PR 127 в этом кадре (её ставит EmitAnchors).
inline double glowStamp=-1.;
inline int glowUsed=0;
// Сколько спрайтов нужно нашему слою в текущей фазе удара.
inline int Reserve(Kind kind,float t)
{
    if(t<.55f) return 3;
    return kind==Kind::Wheel?5:kind==Kind::Stab?6:1;
}
// Проверка условий и обновление состояния удара. nullptr — эффект сейчас не нужен.
inline State* Update(BMD* b,int type,CHARACTER* c,PART_t* f,int renderType,float& t)
{
    const auto& p=Get();
    if(!p.on || !b || !c || !f || f!=&c->Weapon[0] || f->Level!=15 ||
       (type!=MODEL_SWORD+41 && type!=MODEL_SWORD+29) ||
       gCharacterManager.GetBaseClass(c->Class)!=CLASS_KNIGHT ||
       !(renderType==0 || renderType==RENDER_TEXTURE) || !EquilibriumWeaponGrade::InPlayerPass(c)) return nullptr;
    OBJECT* o=&c->Object;
    if(o->Alpha<1.f || g_isCharacterBuff(o,eBuff_Cloaking)) return nullptr;
    State& s=StateOf(c);
    if(s.updated!=WorldTime){
        s.updated=WorldTime;
        const Kind kind=KindOf(o->CurrentAction);
        // Новый удар перезапускает эффект, только если прошлый уже доиграл или сменился вид удара:
        // при быстрых повторах Death Stab (кадры 1–3 на взмах) эффект идёт целиком, цикл за циклом,
        // а не застревает в начале.
        const bool newSwing=kind!=Kind::None && (o->CurrentAction!=s.action || o->AnimationFrame+.5f<s.frame);
        if(newSwing && (s.kind==Kind::None || s.kind!=kind)){
            s.start=WorldTime; s.kind=kind; s.tipCount=0;
            Trace(kind==Kind::Stab?"start stab":kind==Kind::Wheel?"start wheel":"start normal");
        }
        s.action=o->CurrentAction; s.frame=o->AnimationFrame;
    }
    if(s.kind==Kind::None) return nullptr;
    const float duration=s.kind==Kind::Wheel?p.wheelMs:s.kind==Kind::Stab?p.stabMs:p.normalMs;
    t=static_cast<float>(WorldTime-s.start)/duration;
    if(t<0.f || t>1.f){ if(t>1.f) s.kind=Kind::None; return nullptr; }
    return &s;
}
// Замена вызова EmitBoneEffects для этих двух мечей. Вне удара — штатный PR 127 как есть.
// Во время удара общий лимит 10 делится: нашему слою Reserve(), якорям Glow/Accent остальное
// (каждый N-й якорь, тот же цвет и мерцание, что в PR 127); блики Flare и частицы на ~0,4 с удара
// пропускаются. Свежая версия PR 127 (b4282b2) сама держит ≤10; в базе r4 стоит ранняя, без лимита:
// у Mantra Sword 11 якорей-спрайтов, у Equilibrium Sword 16 — поэтому r7b получал бюджет 0.
inline void EmitAnchors(BMD* b,float (*bones)[3][4],int type,OBJECT* owner,CHARACTER* c,PART_t* f,int renderType)
{
    float t=0.f;
    State* s=Update(b,type,c,f,renderType,t);
    glowStamp=WorldTime;
    if(!s){
        Equilibrium::WeaponFx::EmitBoneEffects(b,bones,type,owner);
        glowUsed=GlowSpritesPr127(b);
        return;
    }
    using namespace Equilibrium::WeaponFx;
    const int cap=std::max(0,10-Reserve(s->kind,t));
    const ModelInfo& info=InfoOf(b);
    int anchors=0;
    for(const auto& bone:info.bones) anchors+=(bone.kind==BoneKind::Glow || bone.kind==BoneKind::Accent)?1:0;
    const int stride=anchors>cap && cap>0?(anchors+cap-1)/cap:1;
    const Palette& palette=PaletteOf(SeriesOf(type));
    const float sec=static_cast<float>(WorldTime)*.001f;
    vec3_t zero={0.f,0.f,0.f},position,light;
    int index=0,used=0;
    for(const auto& bone:info.bones){
        if(bone.kind!=BoneKind::Glow && bone.kind!=BoneKind::Accent) continue;
        if((index++%stride)!=0 || used>=cap) continue;
        const float shimmer=.6f+.4f*sinf(sec*4.f+static_cast<float>(bone.index)*.9f);
        const float* rgb=bone.kind==BoneKind::Glow?palette.fx:palette.accent;
        b->TransformPosition(bones[bone.index],zero,position,true);
        Vector(rgb[0]*shimmer,rgb[1]*shimmer,rgb[2]*shimmer,light);
        CreateSprite(BITMAP_LIGHT,position,bone.kind==BoneKind::Glow?.55f:.45f,light,owner);
        ++used;
    }
    glowUsed=used;
}
inline void TraceDrawn(const State& s,int type,int ours)
{
    static double last=-1e9;
    if(WorldTime-last<300.) return;
    last=WorldTime;
    char line[128];
    std::snprintf(line,sizeof line,"drawn type=%d kind=%s ours=%d glow=%d total=%d",type,
                  s.kind==Kind::Stab?"stab":s.kind==Kind::Wheel?"wheel":"normal",ours,glowStamp==WorldTime?glowUsed:0,
                  ours+(glowStamp==WorldTime?glowUsed:0));
    Trace(line);
}
inline void Emit(BMD* b,float (*weaponBones)[3][4],int type,CHARACTER* c,PART_t* f,int renderType)
{
    float t=0.f;
    State* sp=Update(b,type,c,f,renderType,t);
    if(!sp) return;
    State& s=*sp;
    const auto& p=Get();
    OBJECT* o=&c->Object;
    BMD* body=&Models[o->Type];
    const Bones& bones=BonesOf(body);
    const Blade& blade=BladeOf(b);
    if(!bones.ok || !blade.ok) return;
    int budget=10-(glowStamp==WorldTime?glowUsed:0);
    if(budget<=0) return;
    const int budgetStart=budget;
    vec3_t path[6];
    body->TransformByObjectBone(path[0],o,bones.chest);
    body->TransformByObjectBone(path[1],o,bones.shoulder);
    body->TransformByObjectBone(path[2],o,bones.elbow);
    body->TransformByObjectBone(path[3],o,bones.hand);
    vec3_t base,tip;
    VectorCopy(blade.base,base); VectorCopy(blade.tip,tip);
    b->TransformPosition(weaponBones[0],base,path[4],true);
    b->TransformPosition(weaponBones[0],tip,path[5],true);
    const bool mantra=type==MODEL_SWORD+41;
    vec3_t halo,core;
    if(mantra){ Vector(.35f,.85f,.8f,halo); Vector(1.f,.8f,.38f,core); }
    else      { Vector(.18f,.8f,1.f,halo);  Vector(.7f,1.f,1.f,core); }
    const float k=p.size;
    // 1) Импульс грудь → плечо → перчатка → клинок: первые 55 % времени, плавный разгон.
    if(t<.55f && budget>=2){
        const float u=t/.55f, ease=u*u*(3.f-2.f*u), fade=std::sin(3.14159265f*std::min(u*1.15f,1.f));
        vec3_t at,light;
        Along(path,6,ease,at);
        Vector(halo[0]*fade,halo[1]*fade,halo[2]*fade,light);
        CreateSprite(BITMAP_LIGHT,at,.55f*k,light,o); --budget;
        Vector(core[0]*fade,core[1]*fade,core[2]*fade,light);
        CreateSprite(BITMAP_LIGHT,at,(mantra?.16f:.24f)*k,light,o); --budget;   // у Mantra — тонкая нить
        if(budget>=1 && ease>.08f){
            vec3_t back; Along(path,6,ease-.08f,back);
            Vector(halo[0]*fade*.45f,halo[1]*fade*.45f,halo[2]*fade*.45f,light);
            CreateSprite(BITMAP_LIGHT,back,.4f*k,light,o); --budget;
        }
        TraceDrawn(s,type,budgetStart-budget);
        return;
    }
    const float u=(t-.55f)/.45f, fade=1.f-u;
    vec3_t light;
    if(s.kind==Kind::Wheel){
        // 2) Twisting Slash: дуга по острию — последние положения кончика клинка.
        // Положение кончика раз в ~35 мс: четыре точки дают короткую дугу ~0,14 с при любом FPS.
        if(WorldTime-s.lastTip>=35.){
            s.lastTip=WorldTime;
            if(s.tipCount<4){ VectorCopy(path[5],s.tips[s.tipCount]); ++s.tipCount; }
            else { for(int i=0;i<3;++i) VectorCopy(s.tips[i+1],s.tips[i]); VectorCopy(path[5],s.tips[3]); }
        }
        for(int i=s.tipCount-1;i>=0 && budget>0;--i){
            const float w=fade*(.4f+.6f*static_cast<float>(i+1)/static_cast<float>(s.tipCount));
            Vector(halo[0]*w,halo[1]*w,halo[2]*w,light);
            CreateSprite(BITMAP_LIGHT,s.tips[i],.32f*k,light,o); --budget;
        }
        if(budget>0){ Vector(core[0]*fade,core[1]*fade,core[2]*fade,light); CreateSprite(BITMAP_LIGHT,path[5],.14f*k,light,o); --budget; }
    }else if(s.kind==Kind::Stab){
        // 3) Death Stab: продольный след вдоль клинка и чуть дальше острия, гаснет к концу выпада.
        constexpr float steps[]={.15f,.4f,.65f,.9f,1.12f};
        for(float a:steps){
            if(budget<=0) break;
            vec3_t at; Lerp3(path[4],path[5],a,at);
            const float w=fade*(a>1.f?.5f:1.f);
            Vector(halo[0]*w,halo[1]*w,halo[2]*w,light);
            CreateSprite(BITMAP_LIGHT,at,.3f*k,light,o); --budget;
        }
        if(budget>0){ Vector(core[0]*fade,core[1]*fade,core[2]*fade,light); CreateSprite(BITMAP_LIGHT,path[5],(mantra?.12f:.2f)*k,light,o); --budget; }
    }else if(budget>0){
        // Обычный удар: короткое затухание на острие.
        Vector(halo[0]*fade,halo[1]*fade,halo[2]*fade,light);
        CreateSprite(BITMAP_LIGHT,path[5],.35f*k,light,o); --budget;
    }
    TraceDrawn(s,type,budgetStart-budget);
}
}
