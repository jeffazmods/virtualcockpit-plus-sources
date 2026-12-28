// Virtualcockpit++, module du jeu : dessine le cockpit, lit les routes et la liste des contacts. Dans le jeu, il intercepte le dessin du compteur (viser) et le geste du téléphone (Geste).
#include "../mtx-connect/vise.h"
#include "plan3d.h"
#include "icones.h"
#include "appel.h"
#include "ecran.h"
#include "message.h"
#include "vise_gameui.hpp"
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <future>
#include <map>
#include <mutex>
#include <thread>
#ifndef CIBLE
#define CIBLE GetCurrentProcess()   // le contrôle hors jeu lit le jeu ouvert à côté
#endif
namespace {
const vise_host_api_v1* api{};vise_handle_t evEtat{},evListe{},evRoute{},evBord{},evSignal{},evBasses{},evAudio{},ecran{},passage{};
template<size_t N> constexpr vise_str_view_t sv(const char (&s)[N]) { return {s,N-1}; }
void note(const std::string& s,vise_log_level_t n=VISE_LOG_INFO) { auto t="Virtualcockpit++ : "+s;api->log(api->ctx,n,{t.data(),t.size()}); }
// Adresses de la version 1.0.2.1. Toujours lues par Windows : une mauvaise adresse rend faux, jamais un plantage.
constexpr uint64_t Taille=184995840,Gestionnaire=0x0999ABD8,VtTexte=0x061A2C90;constexpr uint32_t Pause=0x01C46AD2,Telephone=0xC44A10D7;
uint64_t base{};
bool lire(uint64_t a,void* v,size_t n) { SIZE_T c=0;return a>0x10000 && ReadProcessMemory(CIBLE,(void*)a,v,n,&c) && c==n; }
template<class T> T lu(uint64_t a) { T v{};if (!lire(a,&v,sizeof v)) v=T{};return v; }
bool montre(uint32_t nom) {
    auto g=lu<uint64_t>(base+Gestionnaire),t=lu<uint64_t>(g+0x20);int n=min<int>(lu<uint16_t>(g+0x28),128);
    for (int i=0;i<n;i++) if (lu<uint32_t>(t+16*i)==nom) return lu<uint8_t>(lu<uint64_t>(t+16*i+8)+0x3A)==2;
    return false;
}
// Les noms de la liste Contacts : textes à 132 points du bord, rangés sous .../2/0/2/0/<ligne>/1/2 dans le téléphone.
// shortcut: parcourt la mémoire de l'interface (2 Go d'adresses, en tâche de fond, téléphone ouvert seulement), à remplacer si le chemin direct vers cet écran est trouvé.
std::map<int,uint32_t> contacts(const std::atomic<bool>& fin) {
    std::map<int,uint32_t> r;std::vector<uint8_t> b(4<<20);const uint64_t vt=base+VtTexte;
    auto rang=[](uint64_t x,uint64_t& p) { p=lu<uint64_t>(x+0x70);auto l=lu<uint64_t>(p+0x170);int n=min<int>(lu<uint16_t>(p+0x16C),300);for (int i=0;i<n;i++) if (lu<uint64_t>(l+8*i)==x) return i;return -1; };
    for (uint64_t a=0x100000000;a<0x180000000 && !fin;) {
        MEMORY_BASIC_INFORMATION m;if (!VirtualQueryEx(CIBLE,(void*)a,&m,sizeof m)) break;uint64_t z=uint64_t(m.BaseAddress)+m.RegionSize;
        if (m.State==MEM_COMMIT && (m.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE)) && !(m.Protect&(PAGE_GUARD|PAGE_WRITECOMBINE|PAGE_NOCACHE))) for (;a<z && !fin;a+=b.size()) {
            size_t n=size_t(min<uint64_t>(b.size(),z-a));if (!lire(a,b.data(),n)) continue;
            for (size_t i=0;i+8<=n;i+=8) if (*(uint64_t*)&b[i]==vt) {
                auto x=a+i;auto code=lu<uint32_t>(x+0x198);if (!code || std::fabs(lu<float>(x+0x120)-132)>.6f) continue;
                const int chemin[]{2,1,-1,0,2,0,2};uint64_t w=x,p=0;bool bon=true;for (int c:chemin) { int k=rang(w,p);bon=k>=0 && (c<0 || k==c);if (!bon) break;w=p; }
                float y=lu<float>(x+0x124);if (bon && std::isfinite(y) && std::fabs(y)<1e6f) r[int(y)]=code;
            }
        }
        a=z;
    }
    return r;
}
// --- Partagé entre le script, le dessin et l'affichage.
struct Commande { Etat e;Coins q;bool visible=false,banniere=false,ecran=false,cacheMini=false;int colle=0,grand=0,invite=0,mains=0,toile=1024;float large=.56f,fondu=1;std::wstring noteBan; };   // grand : l'afficheur agrandi est là ; toile : la largeur de la place du compteur dans l'écran de la voiture, en points ; large : sa largeur, en part de l'écran
std::mutex verrou;std::condition_variable reveil;Commande cmd;uint64_t numero=0;Suivi suivi;float retard=1;ULONGLONG recu{};ULONGLONG bassesA{};std::shared_ptr<Vue> image,grande,ban,imageInvite,imageVolet;uint64_t voletNo=0, imageNo=0,banNo=0,inviteNo=0;std::atomic<bool> fin{false};std::atomic<float> ecranL{1920},ecranH{1080};std::string trouves;bool aDire=false,tous=false;
double instant() { static const double f=[] { LARGE_INTEGER q;QueryPerformanceFrequency(&q);return double(q.QuadPart); }();LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart/f; }
std::thread peintre,annuaire,cartographe;Monde monde;std::atomic<bool> mondeLu{false};std::shared_ptr<Plaque> plaque;Icones icones;
// Prépare le fond de carte autour de la voiture, à part, pour que le dessin n'attende jamais.
void cartographier() {
    try {
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        HMODULE m=nullptr;wchar_t f[1024]{};GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&cartographier,&m);GetModuleFileNameW(m,f,1000);std::wstring nom(f);nom=nom.substr(0,nom.find_last_of(L"\\/")+1)+L"virtualcockpit_carte.bin";
        if (monde.charger(nom.c_str())) note("carte du monde lue, "+std::to_string(monde.icones.size())+" icônes.");else note("virtualcockpit_carte.bin est absent à côté du module : carte sans mer, sans immeubles et sans icônes.",VISE_LOG_WARN);mondeLu=true;
        std::vector<Troncon> t;Lieu ou{1e9f,1e9f};ULONGLONG quand=0;std::shared_ptr<Plaque> p;
        while (!fin) {
            Sleep(15);Lieu c;int style;bool nu,actif;{ std::lock_guard g(verrou);auto& e=cmd.e;c={e.x,e.y};style=e.style;nu=nuit(e);actif=(cmd.visible || cmd.ecran) && (e.page==GPS || e.page==ACCUEIL); }
            if (!actif) continue;auto t0=GetTickCount64();float d=std::hypot(c.x-ou.x,c.y-ou.y);bool refaire=!p || p->style!=style || p->nuit!=nu || d>60;
            if (d>60 || t0-quand>3000) { auto r=routes(lire,base,c,1000);quand=t0;if (r.size()!=t.size() && (!r.empty() || d>1000)) t.swap(r),refaire=true;else if (!r.empty()) t.swap(r); }
            if (!refaire) continue;p=Atelier::peindre(monde,t,c,style,nu);ou=c;std::lock_guard g(verrou);plaque=p;
        }
    } catch (...) { note("la carte s'est arrêtée.",VISE_LOG_ERROR); }
}
std::vector<Replique> repliques;uint64_t repliquesNo=0;double titreA=-99;bool voletMontre=false;   // sous le verrou ; titreA : la dernière fois que quelqu'un parlait
// La taille du volet, en 1080 de haut, d'après la place de l'afficheur agrandi dans l'écran (de 0 à 1). Par pas de 4, pour ne pas refaire son image à chaque frisson.
struct CadreVolet { float l=0,h=0; };
CadreVolet cadreVolet(const Coins& q,float ecran) { const float g=min(q.x[0],q.x[3])*1080*ecran,h=(q.y[3]-q.y[0])*1080;return {std::floor(std::clamp(g-Dessin::VoletM-10,0.f,440.f)/4)*4,std::floor(max(0.f,h*.8f)/4)*4}; }
// Le dessin part dès que le script envoie de nouvelles valeurs, une fois par image du jeu : avec une attente fixe, le compteur tombait à 25 images par seconde et les aiguilles sautaient.
bool glisse=false;   // glisse : une animation est en cours, on redessine même sans nouvelle valeur
// L'échelle de son image : au point près quand sa taille ne bouge pas, les petits textes restent nets ; sinon par pas de 5 %. Jamais plus de 1440 de large.
float echelleHud(float l,bool fixe) { const float k=l/CockpitL;return fixe && k<=1 ? max(k,.35f) : std::ceil(std::clamp(k*1.1f,.35f,1.f)*20)/20; }
void peindre() {
    try {
        Dessin d,dg;Vue volet;float largeAvant=0;ULONGLONG grandA=0;uint64_t fait=0;std::wstring nBan;uint32_t cBan=0;bool oBan=false;double somme=0,duree=0,avant=0;int combien=0;bool ligne=false;LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);
        while (!fin) {
            Commande c;uint64_t n;std::shared_ptr<Plaque> p;{ std::lock_guard g(verrou);c=cmd;n=numero;p=plaque;if (GetTickCount64()-bassesA>600) c.e.basses={}; }   // Subwoofer++ s'est tu : sa bande s'en va
            // La ligne du mode, en vue extérieure : redessinée à chaque tour tant qu'elle est là.
            if (c.invite || ligne) { auto l=std::make_shared<Vue>(d.invite(c.invite && GetTickCount64()-recu<400,c.e.mode,std::clamp(ecranH/1080,.5f,2.5f),c.invite>1));ligne=!l->rgba.empty();std::lock_guard g(verrou);imageInvite=ligne ? l : nullptr;inviteNo++; }
            if (!c.grand && grandA && GetTickCount64()-grandA>600) { grandA=0;volet={};std::lock_guard g(verrou);grande=nullptr;imageVolet=nullptr;voletMontre=false;repliques.clear(); }   // il a fini de s'effacer : à la prochaine ouverture, pas de vieille image
            if ((n==fait && !glisse) || !(c.visible || c.ecran)) { std::unique_lock g(verrou);reveil.wait_for(g,std::chrono::milliseconds(ligne ? 10 : 30),[&] { return fin || numero!=n; });continue; }
            const double debut=instant();QueryPerformanceCounter(&a);fait=n;auto t0=GetTickCount64();float eL=ecranL,eH=ecranH;Coins q=c.q;for (int i=0;i<4;i++) q.x[i]*=eL,q.y[i]*=eH;float ec=std::clamp(std::hypot(q.x[1]-q.x[0],q.y[1]-q.y[0])/CockpitL*1.15f,.35f,1.f);ec=std::ceil(ec*20)/20;if (!c.visible) ec=c.toile/CockpitL;   // point pour point : étirée ou tassée, l'image perdait des lignes entières dans les lettres
            if (mondeLu) d.monde=dg.monde=&monde;   // par pas de 5 % : le cadre et les cadrans préparés resservent
            // Agrandi : sa propre image, à sa taille finale. Celle de l'écran de la voiture continue dessous, au même rythme.
            // Les deux ensemble, chacune sur son fil : l'une après l'autre, elles ne tenaient pas dans une image du jeu. Elles ne partagent que la carte, que personne ne modifie.
            std::shared_ptr<Vue> v,w,u;std::future<Vue> f1;bool vif=false;
            if (c.grand) { f1=std::async(std::launch::async,[&] { auto s=agrandi(c.e);s.loupe=loupe(c.large);return dg.cockpit(s,p.get(),echelleHud(c.large*eL,c.large==largeAvant)); });grandA=t0; }
            if (!c.grand || c.ecran) { v=std::make_shared<Vue>(d.cockpit(c.e,p.get(),c.grand ? 1024/CockpitL : ec));vif=d.enMouvement(); }
            if (c.grand) { u=std::make_shared<Vue>(f1.get());vif|=dg.enMouvement();
                // Les sous-titres : le volet s'ouvre quand on parle, reste le temps d'un appel, et se vide une fois refermé.
                std::vector<Replique> r;uint64_t n2;double dite;{ std::lock_guard g(verrou);r=repliques;n2=repliquesNo;dite=titreA; }const auto k=cadreVolet(c.q,eL/eH);const bool ouvre=k.l>=200 && !r.empty() && (instant()-dite<6 || c.e.coup.etat>=2);
                if (dg.volet(volet,ouvre,r,n2,k.l,k.h,std::clamp(eH/1080,.5f,2.5f),c.e.opacite)) { auto z=volet.rgba.empty() ? nullptr : std::make_shared<Vue>(volet);std::lock_guard g(verrou);imageVolet=z;voletNo++;voletMontre=z!=nullptr;if (!z && repliquesNo==n2) repliques.clear();vif|=z!=nullptr; }
            }glisse=vif;largeAvant=c.large;
            if (c.banniere && (c.noteBan!=nBan || c.e.accent!=cBan || c.e.ouvert!=oBan)) { w=std::make_shared<Vue>(d.banniere(c.e.accent,c.noteBan,c.e.ouvert,std::clamp(min(eL,eH*16/9)*.288f/560,.5f,1.8f)));nBan=c.noteBan;cBan=c.e.accent;oBan=c.e.ouvert; }
            { std::lock_guard g(verrou);if (v && !v->rgba.empty()) { image=v;imageNo++; }if (u && !u->rgba.empty()) { grande=u;imageNo++; }if (w) { ban=w;banNo++; } }
            QueryPerformanceCounter(&b);somme+=(b.QuadPart-a.QuadPart)*1e3/f.QuadPart;duree+=min(debut-avant,.1);avant=debut;if (++combien==300) { char q[80];snprintf(q,sizeof q,"300 images, %.1f ms chacune, %.0f par seconde.",somme/300,300/duree);note(q); }
            // 9 ms au moins entre deux dessins : au-delà de 110 images par seconde, une valeur sur deux suffit.
            { std::unique_lock g(verrou);reveil.wait_for(g,std::chrono::milliseconds(15),[&] { return fin || (numero!=n && instant()-debut>.009); }); }
        }
    } catch (...) { note("le dessin s'est arrêté.",VISE_LOG_ERROR); }
}
// L'alerte d'une portière restée ouverte. Dans les réglages audio que le jeu a chargés, chaque habitacle a sa ligne : la clé « WARNING_DOOR_OPEN », le numéro du son, un repère.
// Pour la taire, on y met « aucun son », le numéro des véhicules qui n'en ont pas ; l'original est remis ensuite. Aucun fichier du jeu n'est touché.
struct Alertes {
    static constexpr uint32_t Cle=0xAD6F94A8,Aucun=0x00100003,Repere=0x001FFFFF;struct Ligne { uint64_t a;uint32_t son; };std::vector<Ligne> l;int total=0;
    static bool bonne(const uint32_t* t) { return t[0]==Cle && t[1]>>20==1 && t[2]==Repere; }
    // Il y en a 28 dans cette version. Un bloc qui n'en a pas à peu près autant n'est pas le bon.
    bool chercher(HANDLE p,const std::atomic<bool>& fin,uint64_t de=0x10000,uint64_t a=0x200000000) {
        l.clear();std::vector<uint8_t> b(4<<20);
        while (de<a && !fin) {
            MEMORY_BASIC_INFORMATION m;if (!VirtualQueryEx(p,(void*)de,&m,sizeof m)) break;const uint64_t z=uint64_t(m.BaseAddress)+m.RegionSize;int vues=0;std::vector<Ligne> r;
            if (m.State==MEM_COMMIT && m.Type==MEM_PRIVATE && m.Protect==PAGE_READWRITE) for (uint64_t x=uint64_t(m.BaseAddress);x+12<=z && !fin;x+=b.size()-11) {
                SIZE_T n=0;if (!ReadProcessMemory(p,(void*)x,b.data(),size_t(min<uint64_t>(b.size(),z-x)),&n) || n<12) continue;
                for (auto c=b.data(),f=c+n-11;(c=(uint8_t*)memchr(c,uint8_t(Cle),f-c));c++) { uint32_t t[3];memcpy(t,c,12);if (bonne(t)) { vues++;if (t[1]!=Aucun) r.push_back({x+(c-b.data()),t[1]}); }if (c+1>=f) break; }
            }
            if (vues>=20 && vues<=60) { l=r;total=vues;return !l.empty(); }de=z;
        }
        return false;
    }
    // Rend le nombre de lignes à jour. Chacune est revérifiée avant d'être touchée.
    int mettre(HANDLE p,bool son) { int n=0;for (auto& i:l) { uint32_t t[3]{};SIZE_T c=0;if (!ReadProcessMemory(p,(void*)i.a,t,12,&c) || c!=12 || !bonne(t) || (t[1]!=i.son && t[1]!=Aucun)) continue;const uint32_t v=son ? i.son : Aucun;n+=t[1]==v || (WriteProcessMemory(p,(void*)(i.a+4),&v,4,&c) && c==4); }return n; }
};
std::atomic<bool> sonPorte{true};
void suivrePorte(Alertes& al,bool& coupee) {
    static double quand=-99;static int essais=0;const bool veut=!sonPorte;if (veut==coupee && (!veut || instant()-quand<5)) return;
    if (al.l.empty()) { if (essais>=20 || instant()-quand<10) return;quand=instant();essais++;if (!al.chercher(CIBLE,fin)) { if (al.total) { coupee=veut;return; }if (essais==20) note("alerte de portière introuvable dans le jeu : elle reste.",VISE_LOG_WARN);return; } }
    quand=instant();const int n=al.mettre(CIBLE,!veut);if (veut && !n) { al.l.clear();coupee=false;return; }if (veut!=coupee) note(veut ? "alerte de portière ouverte coupée, "+std::to_string(n)+" habitacles." : "alerte de portière ouverte remise.");coupee=veut;
}
void ecouter() {
    Alertes al;bool coupee=false;SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    try {
        while (!fin) {
            for (int i=0;i<10 && !fin;i++) Sleep(50);if (!fin) suivrePorte(al,coupee);if (fin || !montre(Telephone)) continue;
            auto c=contacts(fin);if (c.empty()) continue;std::string s;char t[32];for (auto& [y,k]:c) { snprintf(t,sizeof t,"%d:%08X ",y,k);s+=t; }
            std::lock_guard g(verrou);if (trouves.find('=')==std::string::npos && s!=trouves) { trouves=s;aDire=true; }   // la lecture directe, avec les photos, passe avant
        }
    } catch (...) {}
    if (coupee) al.mettre(CIBLE,true);
}
void VISE_CALL etat(void*,vise_str_view_t,vise_str_view_t j) {
    try {
        if (!j.len || j.len>8000) return;std::string s(j.data,j.len);auto n=[&](const char* k,double a,double b) { return float(std::clamp(nombre(s,k),a,b)); };auto oui=[&](const char* k) { return nombre(s,k)>0; };
        std::lock_guard g(verrou);auto& e=cmd.e;recu=GetTickCount64();cmd.visible=oui("visible");cmd.invite=int(n("invite",0,2));cmd.fondu=n("fondu",0,1);cmd.cacheMini=oui("cachemini");cmd.mains=int(n("mains",0,1));cmd.ecran=oui("ecran");cmd.toile=int(n("toile",0,2048));if (cmd.toile<512) cmd.toile=1024;cmd.colle=int(n("numero",0,65535));cmd.banniere=oui("banniere");for (int i=0;i<4;i++) { char k[4]{'x',char('0'+i)};cmd.q.x[i]=n(k,-3,4);k[0]='y';cmd.q.y[i]=n(k,-3,4); }cmd.noteBan=texte(s,"noteban");cmd.grand=int(n("grand",0,4));cmd.large=n("large",.1,1);retard=n("suivi",0,3);if (cmd.visible) suivi.noter(instant(),cmd.q);else suivi.vider();
        e.page=int(n("page",0,ACCUEIL));e.mode=int(n("mode",0,2));e.forme=int(n("forme",0,6));e.ratio=n("ratio",.2,.9);e.sel=int(n("sel",0,999));e.style=int(n("style",0,4));e.curseur=int(n("curseur",0,11));{ static std::string de;std::string cle;for (wchar_t w:texte(s,"voiture")) cle+=char(w);if (cle!=de) de=cle,e.perso=iconeVoiture(cle),e.plan=iconeVoiture(cle,false); }e.dispo=int(n("dispo",0,3));e.cadran=int(n("cadran",0,3));e.media=texte(s,"media");e.coup={int(n("appel",0,3)),int(n("appelSel",0,1)),texte(s,"appelNom"),texte(s,"appelStatut"),uint32_t(nombre(s,"appelPhoto"))};e.accent=0xFF000000|uint32_t(n("accent",0,16777215));{ const float o=n("opacite",0,1);e.opacite=o>0 ? o : 1; }e.ouvert=oui("ouvert");e.relief=oui("relief");e.grands=oui("grands");e.mph=oui("mph");
        e.tours=n("tours",0,20000);e.vitesse=n("vitesse",0,999);e.essence=n("essence",0,1);e.huile=n("huile",-50,300);e.eau=n("eau",-50,300);e.temp=n("temp",-90,90);e.km=n("km",0,9999999);e.limite=n("limite",0,400);e.avance=n("avance",0,1);
        // Choix de Jeff : puissance affichée divisée par 2, le couple s'en déduit. La mesure enregistrée reste entière.
        e.ch=n("ch",-1,5000)/2;{ std::vector<int> b;for (auto& x:couper(texte(s,"courbe"),L';')) if (b.size()<32) b.push_back(std::clamp(int(wcstol(x.c_str(),nullptr,10)),0,5000)/2);e.courbe=b; }e.x=n("x",-1e6,1e6);e.y=n("y",-1e6,1e6);e.cap=n("cap",-720,720);e.zoom=n("zoom",.4,3);e.zoomVu=n("zoomvu",0,1);e.reste=n("reste",0,1e6);e.heure=int(n("heure",0,23));e.minute=int(n("minute",0,59));
        e.phares=int(n("phares",0,2));e.frein=oui("frein");e.moteur=int(n("panne",0,2));e.defaut=int(n("defaut",0,4));e.clign=int(n("clign",0,3));e.regul=n("regul",0,999);e.pneus=int(n("pneus",0,15));e.feux=int(n("feux",0,3));e.marche=oui("marche");e.moyen=oui("moyen");e.conso=n("conso",-1,999);e.moyenne=n("moyenne",-1,999);e.portee=n("portee",-1,99999);e.revision=n("revision",0,PasRevision);e.egal=oui("egal");e.icoSub=oui("icosub");e.razRev=oui("razrev");e.sonPorte=!oui("muet");sonPorte=e.sonPorte;e.raz=s.find("\"raz\":")==s.npos ? -1 : n("raz",-1,8);e.porte=int(n("porte",0,63));e.rapport=texte(s,"rapport");e.marque=texte(s,"marque");e.modele=texte(s,"modele");e.rue=texte(s,"rue");e.rueSuite=texte(s,"rueSuite");numero++;reveil.notify_one();
    } catch (...) {}
}
void VISE_CALL liste(void*,vise_str_view_t,vise_str_view_t j) {
    try { std::vector<Rang> r;for (auto& l:couper(texte(std::string(j.data,j.len),"rangs"),L'\n')) { auto c=couper(l,L'\t');c.resize(4);if (!c[0].empty()) r.push_back({c[0],c[1],c[2],uint32_t(wcstoul(c[3].c_str(),nullptr,10))}); }std::lock_guard g(verrou);cmd.e.rangs=r;std::string s(j.data,j.len);if (cmd.e.page!=ACCUEIL && s.find("\"page\":")!=s.npos) cmd.e.page=std::clamp(int(nombre(s,"page")),0,int(AFFICHAGE));if (s.find("\"sens\":")!=s.npos) cmd.e.sens=nombre(s,"sens")<0 ? -1 : 1;numero++; } catch (...) {}
}
std::vector<Lieu> points(const std::string& s) { std::vector<Lieu> r;for (auto& l:couper(texte(s,"points"),L';')) { Lieu p;if (swscanf(l.c_str(),L"%f,%f",&p.x,&p.y)==2 && std::fabs(p.x)<1e6f && std::fabs(p.y)<1e6f) r.push_back(p); }return r; }
void VISE_CALL route(void*,vise_str_view_t,vise_str_view_t j) { try { auto r=points(std::string(j.data,j.len));std::lock_guard g(verrou);cmd.e.route=r;numero++; } catch (...) {} }
void VISE_CALL bord(void*,vise_str_view_t,vise_str_view_t j) { try {
    const std::string s(j.data,j.len);auto r=points(s);for (auto& p:r) p.x=std::clamp(p.x,0.f,1.f),p.y=std::clamp(p.y,0.f,1.f);
    std::vector<float> t;for (auto& n:couper(texte(s,"trois"),L',')) { const float v=wcstof(n.c_str(),nullptr);if (v>=0 && v<=1) t.push_back(v); }if (t.size()!=10 || t[2]<.03f || t[5]<.03f || t[8]-t[6]<.05f || t[9]-t[7]<.05f) t.clear();
    std::lock_guard g(verrou);cmd.e.bord=r;cmd.e.trois=t;cmd.e.fini=nombre(s,"fini")>0;numero++;
} catch (...) {} }
// Subwoofer++ dit le rythme : l'icône du HUD bat avec lui.
void VISE_CALL bandeau(void*,vise_str_view_t,vise_str_view_t j) { try {
    if (!j.len || j.len>2000) return;const std::string s(j.data,j.len);auto v=[&](const char* k,double a,double b) { return float(std::clamp(nombre(s,k),a,b)); };auto a=[&](const char* k) { return s.find("\""+std::string(k)+"\":")!=s.npos; };
    Basses b;b.la=true;b.marche=v("marche",0,1)>0;b.g=v("gauche",0,1);b.d=v("droite",0,1);if (a("db")) b.db=v("db",0,250);if (a("ecart")) b.ecart=v("ecart",-9999,9999);std::lock_guard g(verrou);cmd.e.basses=b;bassesA=GetTickCount64();numero++;
} catch (...) {} }
// L'onglet AUDIO : l'égaliseur de Subwoofer++ (« 0,3,-2 », en dB) et ce que joue la radio, une lettre par bande.
void VISE_CALL audio(void*,vise_str_view_t,vise_str_view_t j) { try {
    if (!j.len || j.len>2000) return;const std::string s(j.data,j.len);std::vector<float> q,p;for (auto& x:couper(texte(s,"eq"),L',')) if (q.size()<7 && !x.empty()) q.push_back(std::clamp(wcstof(x.c_str(),nullptr),-12.f,12.f));
    for (wchar_t w:texte(s,"spectre")) if (p.size()<64) p.push_back((w>=L'0' && w<=L'9' ? w-L'0' : w>=L'A' && w<=L'Z' ? w-L'A'+10 : w>=L'a' && w<=L'z' ? w-L'a'+36 : 0)/61.f);
    std::lock_guard g(verrou);cmd.e.eq=q;cmd.e.spectre=p;if (cmd.e.egal) numero++;
} catch (...) {} }
// L'image du cockpit devient une texture du jeu, que le script pose dans l'écran du véhicule : une par image dessinée, comme l'afficheur agrandi, sur le fil des scripts.
// VISE détruit aussitôt l'image qu'on remplace, alors que le jeu en dessine encore les deux ou trois dernières : il plantait. Huit images tournent, chacune est au repos depuis sept envois, donc sept images du jeu au moins, quand elle est refaite.
using Createur=vise_status_t(VISE_CALL*)(void*,const char*,uint32_t,uint32_t,const uint8_t*,size_t,uint64_t*);Createur creerImage{};
void envoyerTexture() {
    static vise_gameui_api_v1 t{};static int etape=0,rates=0,envois=0;static std::shared_ptr<Vue> faite;static double quand=0,somme=0;if (etape<0) return;
    std::shared_ptr<Vue> v;{ std::lock_guard g(verrou);if (!cmd.ecran || !image || image==faite || GetTickCount64()-recu>400) return;v=faite=image; }
    quand=instant();
    if (!creerImage) {
        auto core=GetModuleHandleW(L"vise_core.dll");auto get=core ? reinterpret_cast<int(VISE_CALL*)(void*,uint32_t)>(GetProcAddress(core,"vise_core_get_gameui_api")) : nullptr;constexpr uint32_t faut=offsetof(vise_gameui_api_v1,picture_rgba)+sizeof t.picture_rgba;
        bool ok=false;for (uint32_t n=sizeof t;get && !ok && n>=faut;n-=8) { t={};ok=get(&t,n) && t.size>=faut && t.picture_rgba; }
        if (!ok) { etape=-1;note("cette version de VISE ne crée pas de texture : le cockpit reste posé par-dessus.",VISE_LOG_WARN);return; }creerImage=t.picture_rgba;
    }
    char nom[]="vc_compteur0";nom[11]+=char(envois%8);uint64_t k=0;auto s=creerImage(t.ctx,nom,uint32_t(v->l),uint32_t(v->h),v->rgba.data(),v->rgba.size(),&k);somme+=instant()-quand;
    if (s!=VISE_OK) { if (++rates==20) { etape=-1;note("VISE refuse la texture, erreur "+std::to_string(int(s))+" : le cockpit reste posé par-dessus.",VISE_LOG_ERROR);api->emit_event(api->ctx,sv("cockpit.texture"),sv("{\"cle\":\"\"}"),0); }return; }
    rates=0;if (++envois==150) { char q[80];snprintf(q,sizeof q,"150 textures, %.2f ms chacune pour le jeu.",somme/150*1e3);note(q); }
    char q[80];int l=snprintf(q,sizeof q,"{\"cle\":\"0x%016llX\",\"nom\":%u}",(unsigned long long)k,joaat(nom));api->emit_event(api->ctx,sv("cockpit.texture"),{q,size_t(l)},0);
}
// L'appel en cours et la liste des contacts, lus 5 fois par seconde sur le fil des scripts.
void suivreAppel() {
    static double quand=0,dite=0;static Telephonie::Appel avant;static std::vector<Telephonie::Contact> l;if (instant()-quand<.2) return;quand=instant();
    const uint64_t tas=lu<uint64_t>(base+Telephonie::Memoire);auto photo=[](uint64_t k) { return k>>32 && mondeLu && monde.icones.count(Telephonie::plie(k)); };
    static Telephonie::Fil fil;auto a=Telephonie::appel(lire,base,tas,photo);if (!fil.suivre(a)) return;std::string s;char q[160];
    if (!(a==avant) || instant()-dite>1) {
        for (auto n:a.noms) { snprintf(q,sizeof q,"%08X ",n);s+=q; }snprintf(q,sizeof q,"\",\"statut\":\"%08X\",\"fiche\":%d,\"photo\":%u,\"contacts\":%d}",a.statut,int(a.fiche),a.photo ? Telephonie::plie(a.photo) : 0u,int(a.contacts));
        s="{\"etat\":"+std::to_string(a.etat)+",\"noms\":\""+s+q;if (!(a==avant)) note("appel : "+s);avant=a;dite=instant();api->emit_event(api->ctx,sv("cockpit.appel"),{s.data(),s.size()},0);
    }
    if (!a.contacts) { l.clear();return; }auto n=Telephonie::contacts(lire,base,tas,0x38);const bool complete=!n.empty();if (!complete) n=Telephonie::contacts(lire,base,tas,0x30);if (n.empty() || n==l) return;l=n;s.clear();
    for (size_t i=0;i<l.size();i++) { snprintf(q,sizeof q,"%d:%08X=%u ",l[i].rang,l[i].nom,l[i].photo ? Telephonie::plie(l[i].photo) : 0u);s+=q; }std::lock_guard g(verrou);trouves=s;tous=complete;aDire=true;
}
// Le téléphone du jeu obéit à des signaux, ceux de ses propres boutons. Le script en demande un, il part ici, sur le fil des scripts : la fonction du jeu ne marche que là.
struct Signal { uint32_t type=0xB841988C;int rang=0;uint32_t code=0,libre=0;uint64_t suite=0; };static_assert(sizeof(Signal)==24);
constexpr uint64_t Poster=0x01B96760,File=0x078AEF38,FileLue=0x09E249A8;constexpr uint32_t Canal=0xC44A10D7;
constexpr uint8_t PosterDebut[]{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x78,0x01,0x00,0x00,0xC5,0x78,0x29,0x84,0x24,0x60,0x01,0x00,0x00,0xC5,0xF9,0x7F,0xBC,0x24,0x50,0x01,0x00,0x00,0xC5,0xF9,0x7F};
using Posteur=int(uint64_t,uint32_t,const Signal*);std::vector<Signal> signaux;
Posteur* posteur() { uint8_t o[sizeof PosterDebut]{};auto f=lu<uint64_t>(base+File);return lire(base+Poster,o,sizeof o) && !memcmp(o,PosterDebut,sizeof o) && f && f==lu<uint64_t>(base+FileLue) ? (Posteur*)(base+Poster) : nullptr; }
void VISE_CALL consigne(void*,vise_str_view_t,vise_str_view_t j) {
    try {
        std::string s(j.data,j.len);constexpr uint32_t codes[]{0x26D96F23,joaat("contacts"),joaat("call"),joaat("exit")};   // choisir une ligne, ouvrir Contacts, Appeler, retour
        double o=nombre(s,"ordre"),r=nombre(s,"rang");if (s.find("\"ordre\":")==s.npos || !(o>=0 && o<=3) || !(r>=0 && r<=400)) return;
        Signal x;x.code=codes[int(o)];x.rang=int(r);std::lock_guard g(verrou);if (signaux.size()<8) signaux.push_back(x);
    } catch (...) {}
}
void envoyerSignaux(Posteur*(*trouver)()=posteur) {
    std::vector<Signal> l;{ std::lock_guard g(verrou);l.swap(signaux); }if (l.empty()) return;
    auto p=trouver();if (!p) { note("le téléphone du jeu n'est pas celui attendu : aucun signal envoyé.",VISE_LOG_ERROR);return; }for (auto& s:l) p(lu<uint64_t>(base+File),Canal,&s);
}
// À chaque image, le jeu demande ici où peindre le compteur d'une voiture, puis efface cette image et y met ses aiguilles. Quand c'est la nôtre, on répond « nulle part » :
// il saute alors son dessin tout seul, comme pour une voiture sans écran. Appelé sur un autre fil que les scripts : ne rien faire de plus ici.
constexpr uint64_t Viser=0x00965DB0;constexpr uint8_t ViserDebut[]{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x48,0x44,0x0F,0xB6,0x41,0x30};
using Viseur=uint64_t(uint64_t,int);Viseur* viserJeu{};std::atomic<uint64_t> notreCible{0};std::atomic<int> ecartes{0};vise_handle_t crochet{};
uint64_t viser(uint64_t entite,int place) { auto c=viserJeu(entite,place);if (!c || c!=notreCible.load()) return c;ecartes=1;return 0; }
// Dit au script si le compteur de la voiture montre vraiment notre écran. Tant que non, il garde le cockpit posé par-dessus.
void suivreEcran() {
    static double quand=0,dite=0;static int avant=-1;if (instant()-quand<.05) return;quand=instant();int id;{ std::lock_guard g(verrou);if (!cmd.ecran || GetTickCount64()-recu>400) { notreCible=0;return; }id=cmd.colle; }
    notreCible=viserJeu ? Ecrans::cree(lire,base,id,0x50) : 0;static bool dit=false;if (!dit && ecartes) { dit=true;note("le jeu ne dessine plus ses aiguilles dans notre compteur."); }
    int v=Ecrans::etat(lire,base,id);if (v==2 && !notreCible) v=1;if (v==avant && instant()-dite<.5) return;avant=v;dite=instant();char q[24];int l=snprintf(q,sizeof q,"{\"etat\":%d}",v);api->emit_event(api->ctx,sv("cockpit.ecran"),{q,size_t(l)},0);
}
// Où l'on sera 30 m après le prochain virage : le script demande au jeu le nom de cette rue, pour le guidage.
void suivreVirage() {
    static double quand=0;static Lieu dit;static bool dite=false;if (instant()-quand<.2) return;quand=instant();std::vector<Lieu> r;Lieu ici;{ std::lock_guard g(verrou);if (!(cmd.visible || cmd.ecran) || GetTickCount64()-recu>400) return;r=cmd.e.route;ici={cmd.e.x,cmd.e.y}; }
    static Guide guide;const auto w=guide.suivre(r,ici);Lieu o;if (w.sens) { float d=30;size_t i=w.i;o=r[i];for (;i+1<r.size() && d>0;i++) { const float x=r[i+1].x-r[i].x,y=r[i+1].y-r[i].y,L=std::hypot(x,y),t=L>0 ? min(1.f,d/L) : 0;o={r[i].x+x*t,r[i].y+y*t};d-=L; } }
    if (!!w.sens==dite && (!dite || std::hypot(o.x-dit.x,o.y-dit.y)<5)) return;dite=w.sens!=0;dit=o;char q[64]="{}";if (dite) snprintf(q,sizeof q,"{\"x\":%.1f,\"y\":%.1f}",o.x,o.y);api->emit_event(api->ctx,sv("cockpit.virage"),{q,strlen(q)},0);
}
// Relit les icônes deux fois par seconde, 40 par image du jeu au plus. Le jeu donne lui-même leur place, sur son fil.
void suivreIcones() {
    static std::vector<Icones::Case> l;static std::vector<Balise> pretes;static size_t i=0;static double quand=0;static bool dit=false;Lieu ici;
    { std::lock_guard g(verrou);if (!mondeLu || !(cmd.visible || cmd.ecran) || cmd.e.page!=GPS || GetTickCount64()-recu>400) return;ici={cmd.e.x,cmd.e.y}; }
    if (i>=l.size()) { if (instant()-quand<.5) return;quand=instant();l=icones.cases(lire,base);i=0;pretes.clear();if (l.empty()) return; }
    for (int k=0;k<40 && i<l.size();k++,i++) {
        Balise b;if (!icones.une(lire,l[i],b)) continue;vise_native_ctx_v1 c{};c.size=sizeof c;c.arg_count=1;c.args[0]=l[i].id;if (api->invoke_native(api->ctx,0x684259FCDFE3CE68,&c)!=VISE_OK) continue;
        float p[2];memcpy(p,c.returns,8);if (!std::isfinite(p[0]) || !std::isfinite(p[1])) continue;b.x=p[0];b.y=p[1];float d=std::hypot(b.x-ici.x,b.y-ici.y);if (d>4 && d<1600) pretes.push_back(b);   // à moins de 4 m : le point du joueur
    }
    if (i<l.size()) return;
    if (!dit && !pretes.empty()) { dit=true;std::string s=std::to_string(l.size())+" icônes, "+std::to_string(icones.radar)+" sur la carte, "+std::to_string(pretes.size())+" autour :";for (size_t k=0;k<pretes.size() && k<8;k++) { auto& b=pretes[k];char q[96];snprintf(q,sizeof q," %08X%s (%.0f, %.0f) %06X/%06X",b.icone,monde.icones.count(b.icone) ? "" : "?",b.x,b.y,b.teinte,b.fond);s+=q; }note(s); }
    std::lock_guard g(verrou);cmd.e.points=pretes;
}
// La mini-carte du jeu. Son bloc est trouvé en descendant l'interface depuis la racine ; au moindre écart avec ce qui est attendu, on n'y touche pas.
// On la cache avec la fonction dont le jeu se sert lui-même pour la cacher, et on ne la remontre que si c'est nous qui l'avions cachée.
constexpr uint64_t Racine=0x074E40B0,Montrer=0x00B844A0;constexpr uint8_t MontrerDebut[]{0x56,0x48,0x83,0xEC,0x20,0x38,0x91,0x54,0x01,0x00,0x00,0x75,0x06,0x48,0x83,0xC4,0x20,0x5E,0xC3,0x88,0x91,0x54,0x01,0x00,0x00,0xBA,0xA2,0x06,0xA8,0xE1};
// Descend l'interface du jeu depuis sa racine, d'enfant en enfant ; 0 dès qu'un bloc n'est pas celui attendu. p : les blocs traversés.
struct Etage { int rang;uint64_t classe; };
uint64_t descendre(std::initializer_list<Etage> chemin,uint64_t racine=Racine) {
    uint64_t o=base+racine;if (lu<uint64_t>(o)!=base+0x06310BD0) return 0;
    for (auto& c:chemin) { const int n=lu<uint16_t>(o+0x16C);if (n<=c.rang || n>64) return 0;o=lu<uint64_t>(lu<uint64_t>(o+0x170)+8*c.rang);if (lu<uint64_t>(o)!=base+c.classe) return 0; }
    return o;
}
// La liste d'actions que le jeu montre quand HAUT est tenu (« INTERPELLER », « NARGUER »…) : son sommet, en 1080 de haut. Elle a plus ou moins de lignes selon ce qui est proche. 0 : pas à l'écran.
float hautListe() {
    const uint64_t o=descendre({{0,0x0619F590},{0,0x061A16D0},{2,0x06312440},{0,0x06310470},{0,0x0631AD00},{7,0x0631AD00},{0,0x0631AD00}});if (!o || !lu<uint8_t>(o+0x154)) return 0;
    const float ecran=lu<float>(base+Racine+0x11C),y=lu<float>(o+0x124),h=lu<float>(o+0x11C);if (!(ecran>100 && y>ecran*.3f && h>1 && y+h<=ecran)) return 0;return y*1080/ecran;
}
uint64_t miniCarte() {
    const uint64_t o=descendre({{0,0x0619F590},{0,0x061A16D0},{3,0x06312440},{0,0x06310470},{0,0x0631AD00},{2,0x06310470}});
    return o && lu<uint16_t>(o+0x16C)==7 && std::fabs(lu<float>(o+0x118)-764)<1 && std::fabs(lu<float>(o+0x11C)-496)<1 ? o : 0;
}
using Montreur=void(uint64_t,uint8_t);
Montreur* montreur() { uint8_t o[sizeof MontrerDebut]{};return lire(base+Montrer,o,sizeof o) && !memcmp(o,MontrerDebut,sizeof o) ? (Montreur*)(base+Montrer) : nullptr; }
uint64_t miniCachee=0;   // le bloc que nous avons caché
void suivreMini(bool fini=false,Montreur*(*trouver)()=montreur) {
    static int fois=0;static double depuis=0;static bool lache=false;bool veut;{ std::lock_guard g(verrou);veut=!fini && (cmd.cacheMini || voletMontre) && GetTickCount64()-recu<2000; }
    if (!veut && !miniCachee) { fois=0;lache=false;return; }if (veut && lache) return;
    const uint64_t o=miniCarte();if (!o) { if (!veut) miniCachee=0;return; }const uint8_t vue=lu<uint8_t>(o+0x154);auto f=trouver();if (!f) return;
    if (!veut) { if (miniCachee==o && !vue) f(o,1);miniCachee=0;note("mini-carte du jeu remise.");return; }
    if (!vue) return;if (!fois) note("mini-carte du jeu cachée.");if (instant()-depuis>10) depuis=instant(),fois=0;
    if (++fois>60) { lache=true;miniCachee=0;note("le jeu remontre sa mini-carte sans arrêt : elle lui est laissée.",VISE_LOG_WARN);return; }f(o,0);miniCachee=o;
}
// L'indication du GPS du jeu (« Tournez à droite », données « HudDirectionIndicator »), un bloc à part au-dessus de la mini-carte : le cockpit a la sienne, elle suit donc le même réglage.
// Le jeu montre et cache son cadre ; on ne touche qu'à ce qu'il contient, que le jeu laisse toujours montré.
uint64_t directionCachee=0;
void suivreDirection(bool fini=false,Montreur*(*trouver)()=montreur) {
    static bool dit=false;bool veut;{ std::lock_guard g(verrou);veut=!fini && cmd.cacheMini && GetTickCount64()-recu<2000; }if (!veut && !directionCachee) return;
    const uint64_t o=descendre({{0,0x0619F590},{0,0x061A16D0},{3,0x06312440},{0,0x06310470},{0,0x0631AD00},{1,0x06310470},{0,0x0631AD00}});if (!o || lu<uint32_t>(o+0x130)!=0x3B7) { if (!veut) directionCachee=0;return; }
    const bool vu=lu<uint8_t>(o+0x154);auto f=trouver();if (!f) return;
    if (veut) { if (vu) { f(o,0);directionCachee=o;if (!dit) dit=true,note("indication GPS du jeu cachée."); } }else { if (!vu && o==directionCachee) f(o,1);directionCachee=0; }
}
// Les sous-titres du jeu. La réplique en cours est dans un objet fixe (« ~HC_…~Nom:~s~ phrase »), vide quand personne ne parle ; elle se dessine dans une fenêtre à part (données « SubtitleData »), à côté des objectifs, qu'on ne touche pas.
// Tant que l'afficheur agrandi est là, elle passe dans son volet et le jeu ne montre plus la sienne.
constexpr uint64_t EnParole=0x074DD470,ClasseReplique=0x062F6F10,FenetreTitres=0x074E5400;
uint64_t blocTitres() {
    const uint64_t o=descendre({{0,0x0619F590},{0,0x061A16D0},{0,0x06312440},{0,0x06310470},{0,0x0631AD00},{0,0x061A4170}},FenetreTitres);
    return o && lu<uint16_t>(o+0x16C)==5 && lu<uint64_t>(base+EnParole)==base+ClasseReplique ? o : 0;
}
// Un texte du jeu, sans ses marques de couleur ou d'image (« ~b~ », « <C> »). qui : le nom écrit devant, s'il y en a un.
std::wstring motsDe(uint64_t p,std::wstring& qui) {
    qui.clear();char b[513]{};if (p<0x10000) return {};size_t n=512;while (n>=32 && !lire(p,b,n)) n/=2;if (n<32) return {};b[n]=0;std::string s(b),r;
    for (size_t i=0;i<s.size();i++) {
        if (s[i]=='~' || s[i]=='<') { const auto f=s.find(s[i]=='~' ? '~' : '>',i+1);if (f!=s.npos && f-i<40) { if (qui.empty() && r.size()>1 && r.back()==':' && !s.compare(i,3,"~s~")) qui=large(r.substr(0,r.size()-1)),r.clear();i=f;continue; } }
        r+=s[i]=='\n' || s[i]=='\r' ? ' ' : s[i];
    }
    while (!r.empty() && (r.back()==' ' || (r.back()&0xC0)==0x80 && r.size()>=460)) r.pop_back();r.erase(0,r.find_first_not_of(' '));return large(r);
}
uint64_t titresCaches=0;   // le bloc que nous avons caché
void suivreTitres(bool fini=false,Montreur*(*trouver)()=montreur,double t=instant()) {
    static std::wstring qui,dit;static double muet=-99;static bool note1=false;bool veut;{ std::lock_guard g(verrou);veut=!fini && cmd.visible && cmd.grand && GetTickCount64()-recu<400; }veut=veut && !montre(Pause);
    if (!veut && !titresCaches) { qui.clear();dit.clear();return; }const uint64_t b=blocTitres();if (!b) { titresCaches=0;return; }
    std::wstring q,d;if (veut) d=motsDe(lu<uint64_t>(base+EnParole+8),q);
    // Les siens lui sont rendus dès que l'objet est vide : ce qu'il afficherait sans passer par là reste visible.
    if (d.empty()) { if (veut && t-muet<=.3) return;qui.clear();dit.clear();auto f=trouver();if (f && titresCaches==b && !lu<uint8_t>(b+0x154)) f(b,1);titresCaches=0;return; }muet=t;
    { std::lock_guard g(verrou);titreA=t;if (d!=dit || q!=qui) { qui=q;dit=d;repliques.push_back({q,d});if (repliques.size()>12) repliques.erase(repliques.begin());repliquesNo++; } }
    if (!lu<uint8_t>(b+0x154)) return;if (auto f=trouver()) { f(b,0);titresCaches=b;if (!note1) note1=true,note("sous-titres du jeu montrés dans le volet."); }
}
// L'encadré d'appel du jeu, en bas à droite. Il passe dans le même fil que les notifications : on ne cache que lui, reconnu à son type, et seulement pendant un appel par le cockpit, qui a le sien.
constexpr uint32_t TypeAppel=0x28944C77;uint64_t encadreCache=0;
void suivreEncadre(bool fini=false,Montreur*(*trouver)()=montreur) {
    static bool dit=false;bool veut;{ std::lock_guard g(verrou);veut=!fini && cmd.mains && GetTickCount64()-recu<400; }if (!veut && !encadreCache) return;
    const uint64_t fil=descendre({{0,0x0619F590},{0,0x061A16D0},{2,0x06312440},{0,0x06310470},{0,0x0631AD00},{0,0x063100A0},{0,0x0631AD00}}),l=fil ? lu<uint64_t>(fil+0x170) : 0;const int n=fil ? min(int(lu<uint16_t>(fil+0x16C)),16) : 0;auto f=trouver();
    for (int i=0;i<n && f;i++) {
        const uint64_t o=lu<uint64_t>(l+8*i);if (lu<uint64_t>(o)!=base+0x06310470 || lu<uint32_t>(o+0x138)!=TypeAppel) continue;const bool vu=lu<uint8_t>(o+0x154);
        if (veut && vu) { f(o,0);encadreCache=o;if (!dit) dit=true,note("encadré d'appel du jeu caché."); }else if (!veut && !vu && o==encadreCache) f(o,1);
    }
    if (!veut) encadreCache=0;
}
// Le geste du téléphone. Le jeu recrée le téléphone en main dès qu'on le lui retire : pendant un appel par le cockpit, on lui laisse donc croire qu'il est là.
// Six commandes du jeu passent par ici. Pour le joueur, et seulement si le script le demande : créer et changer d'état sont retenus sans être faits, lire rend l'état retenu.
struct Demande { uint64_t* args;uint64_t* retour;int32_t nombre; };using Commandeur=void(Demande*);
enum { Creer,CreerAvec,Lire,Changer,Ranger,Tient };Commandeur* geste[6]{};vise_handle_t crochets[6]{};thread_local bool direct=false;   // direct : notre propre appel, qui va droit au jeu
std::atomic<bool> mainsPrises{false};std::atomic<int> croit{-1},retenus{0};std::atomic<uint64_t> joueur[2]{};   // croit : l'état du téléphone que le jeu croit en main, -1 rangé
bool pourNous(const Demande* c) { return !direct && mainsPrises && c->nombre>=2 && c->args[0]==joueur[0] && c->args[1]==joueur[1]; }   // nombre négatif : le jeu demande autre chose que d'agir
void creer(Demande* c) { if (!pourNous(c) || c->nombre<4) return geste[Creer](c);croit=max(0,int(int32_t(c->args[3])));retenus++; }
void creerAvec(Demande* c) { if (!pourNous(c) || c->nombre<3) return geste[CreerAvec](c);croit=max(0,lu<int32_t>(c->args[2]));retenus++; }
void lireEtat(Demande* c) { if (!pourNous(c) || croit<0) return geste[Lire](c);*c->retour=uint32_t(croit.load()); }
void changer(Demande* c) { if (!pourNous(c) || c->nombre<3) return geste[Changer](c);const int e=int32_t(c->args[2]);if (croit>=0 && e>=0) croit=e;retenus++; }
void ranger(Demande* c) { if (pourNous(c)) croit=-1;geste[Ranger](c); }
void tient(Demande* c) { if (!pourNous(c) || croit<0) return geste[Tient](c);*c->retour=1; }
constexpr struct { uint64_t rva;void* vers;uint8_t debut[20]; } Gestes[]{
    {0x04C12940,(void*)creer,{0x56,0x57,0x48,0x83,0xEC,0x48,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x57,0x48,0x8D,0x3D,0x8A,0x1B}},
    {0x04C128E0,(void*)creerAvec,{0x56,0x57,0x48,0x83,0xEC,0x38,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x36,0x48,0x8D,0x3D,0xEA,0x1B}},
    {0x04C135F0,(void*)lireEtat,{0x56,0x48,0x83,0xEC,0x30,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x55,0x48,0x8D,0x0D,0xDB,0x0E,0xEC}},
    {0x04C16E80,(void*)changer,{0x56,0x48,0x83,0xEC,0x30,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x51,0x48,0x8D,0x0D,0x4B,0xD6,0xEB}},
    {0x04C12E30,(void*)ranger,{0x56,0x57,0x48,0x83,0xEC,0x38,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x5E,0x48,0x8D,0x0D,0x9A,0x16}},
    {0x04BD18B0,(void*)tient,{0x56,0x57,0x48,0x83,0xEC,0x38,0x83,0x79,0x10,0x00,0x48,0x89,0xCE,0x78,0x5F,0x48,0x8D,0x0D,0x1A,0x2C}}};
bool demander(uint64_t nom,std::initializer_list<uint64_t> a,uint64_t r[2]) {
    vise_native_ctx_v1 c{};c.size=sizeof c;for (auto v:a) c.args[c.arg_count++]=v;direct=true;const bool ok=api->invoke_native(api->ctx,nom,&c)==VISE_OK;direct=false;memcpy(r,c.returns,16);return ok;
}
void suivreMains() {
    static double quand=0;static bool dit=false;bool veut;{ std::lock_guard g(verrou);veut=cmd.mains && GetTickCount64()-recu<400; }for (auto g:geste) veut&=g!=nullptr;
    uint64_t r[2]{};if (veut) veut=demander(0x6471F11FF69D8A77,{},r) && r[0];
    if (!veut) { if (mainsPrises.exchange(false)) { croit=-1;note("geste du téléphone rendu au jeu, "+std::to_string(retenus.exchange(0))+" demandes retenues."); }return; }
    const uint64_t a=r[0],b=r[1];joueur[0]=a;joueur[1]=b;mainsPrises=true;
    // Le téléphone est vraiment en main (le jeu l'avait sorti avant) : on note son état, puis on le range pour de bon.
    if (instant()-quand<.3 || !demander(0x7D0DA88AD501AD08,{a,b,0},r) || !(r[0]&0xFF)) return;quand=instant();
    int e=demander(0xA0567FFC02A30D36,{a,b},r) ? int32_t(r[0]) : -1;if (croit<0) croit=max(0,e);demander(0x90BBF18029130F9D,{a,b,1,0},r);if (!dit) { dit=true;note("le téléphone était en main (état "+std::to_string(e)+"), il est rangé et le jeu le croit toujours là."); }
}
void VISE_CALL tic(void*,double) {
    try { suivreMini(); } catch (...) {}
    try { suivreDirection(); } catch (...) {}
    try { suivreTitres(); } catch (...) {}
    try { suivreEncadre(); } catch (...) {}
    try { suivreMains(); } catch (...) {}
    try { suivreIcones(); } catch (...) {}
    try { suivreAppel(); } catch (...) {}
    try { suivreVirage(); } catch (...) {}
    try { envoyerSignaux(); } catch (...) {}
    try { suivreEcran(); } catch (...) {}
    try { envoyerTexture(); } catch (...) {}
    try { std::string s;{ std::lock_guard g(verrou);if (!aDire) return;aDire=false;s="{\"codes\":\""+trouves+"\",\"tous\":"+(tous ? "1}" : "0}"); }if (s.size()<VISE_EVENT_MAX_PAYLOAD_BYTES) api->emit_event(api->ctx,sv("cockpit.contacts"),{s.data(),s.size()},0); } catch (...) {}
}
// VISE refuse plus de 1024 points de côté : l'image est coupée en bandes.
struct Toile {
    std::vector<uint32_t> id;int l=0,h=0;uint64_t no=0;
    void montrer(const vise_draw_api_v1* d,const Vue& v,uint64_t n,float x,float y,float w,float H,float a) {
        if (v.rgba.empty()) return;constexpr int B=1024;if (v.l!=l || v.h!=h) { for (auto i:id) d->destroy_canvas(d->ctx,i);id.clear();l=v.l;h=v.h;no=0;for (int g=0;g<l;g+=B) { auto i=d->create_canvas(d->ctx,min(B,l-g),h);if (!i) { for (auto k:id) d->destroy_canvas(d->ctx,k);id.clear();l=0;static bool dit=false;if (!dit) { dit=true;note("VISE refuse l'image.",VISE_LOG_ERROR); }return; }id.push_back(i); } }
        if (no!=n) { for (size_t k=0;k<id.size();k++) { auto g=k*B*4;d->update_canvas(d->ctx,id[k],v.rgba.data()+g,v.rgba.size()-g,l*4); }no=n; }
        float z=w/l;for (size_t k=0;k<id.size();k++) { int g=int(k)*B;d->draw_canvas(d->ctx,id[k],x+g*z,y,min(B,l-g)*z,H,1,1,1,a); }
    }
};
void VISE_CALL dessiner(void*,const vise_draw_api_v1* d) {
    try {
        if (d->size<offsetof(vise_draw_api_v1,destroy_canvas)+sizeof d->destroy_canvas || d->viewport_width<=0) return;
        static Toile a,b;static bool agr=false;static float fondu=1;std::shared_ptr<Vue> v,w;uint64_t nv,nw;Coins q;bool vis,bn,frais;
        { std::lock_guard g(verrou);v=image;w=ban;nv=imageNo;nw=banNo;if (cmd.visible) { agr=cmd.grand>0;fondu+=((agr ? cmd.fondu : 1)-fondu)*(agr ? .35f : 1); }if (agr && grande) v=grande;q=suivi.a(instant()-suivi.rythme*retard);frais=GetTickCount64()-recu<400;vis=cmd.visible && frais;bn=cmd.banniere; }
        float W=d->viewport_width,H=d->viewport_height;ecranL=W;ecranH=H;for (int i=0;i<4;i++) q.x[i]*=W,q.y[i]*=H;
        // Juste au-dessus de la liste d'actions du jeu, quel que soit son nombre de lignes ; places mesurées en 1080 de haut, comptées depuis le bord droit. Si la liste ne se lit pas : là où elle commence d'habitude.
        { static Toile c;static float yl=0;std::shared_ptr<Vue> l;uint64_t nl;{ std::lock_guard g(verrou);l=imageInvite;nl=inviteNo; }if (!l) yl=0;if (l && !montre(Pause)) { const float z=H/1080,s=hautListe();if (s>0) yl=yl>0 ? yl+(s-yl)*.4f : s;c.montrer(d,*l,nl,W-464*z,std::round(((yl>0 ? yl : 940)-77-Dessin::InviteLigne)*z),Dessin::InviteL*z,Dessin::InviteH*z,1); } }
        // La bannière ne dépend pas de l'afficheur : en vue du siège, seul l'écran de la voiture est allumé et elle doit se lire quand même.
        { static float ab=0;const bool la=bn && w && frais && !montre(Pause);ab=std::clamp(ab+(la ? .12f : -.2f),0.f,1.f);if (ab>0 && w) { const float l=min(W,H*16/9)*.288f;b.montrer(d,*w,nw,std::round((W-l)/2),std::round(H*.04f),l,l*w->h/w->l,ab); } }
        static float alpha=0;bool ok=vis && v && !montre(Pause);alpha=std::clamp(alpha+(ok ? .12f : -.2f),0.f,1.f);if (alpha<=0 || !v) return;
        // Hors du compteur il n'y a rien à dessiner : on garde la dernière place le temps de la disparition.
        static Coins la,forme;static Vue pose;static uint64_t posee=0,pose_no=0;if (ok) la=q;
        // Agrandi et bien en place, il est droit : son image va telle quelle à l'écran, sans perdre de finesse.
        auto pres=[](float a,float b) { return std::fabs(a-b)<.5f; };static Toile g;const bool droit=agr && v!=nullptr && pres(la.x[0],la.x[3]) && pres(la.x[1],la.x[2]) && pres(la.y[0],la.y[1]) && pres(la.y[2],la.y[3]);
        // Le volet des sous-titres sort de derrière l'afficheur : lui d'abord. Son bord droit passe un peu dessous, là où les coins s'arrondissent.
        if (droit) { static Toile c;std::shared_ptr<Vue> l;uint64_t nl;{ std::lock_guard g(verrou);l=imageVolet;nl=voletNo; }if (l) { const float z=H/1080,w=l->l*z/std::clamp(z,.5f,2.5f),h=l->h*z/std::clamp(z,.5f,2.5f);c.montrer(d,*l,nl,la.g()+la.l()*.004f-w,la.h()+(la.t()-h)/2,w,h,alpha*fondu); } }
        // Image déjà à la taille de l'écran : posée point pour point, au ras du bas.
        if (droit && std::fabs(v->l-la.l())<1.5f && std::fabs(v->h-la.t())<1.5f) g.montrer(d,*v,nv,std::round(la.g()),std::round(la.h()+la.t())-v->h,float(v->l),float(v->h),alpha*fondu);
        else if (droit) g.montrer(d,*v,nv,la.g(),la.h(),la.l(),la.t(),alpha*fondu);else {
        // L'image est couchée ici, au moment de l'afficher : préparée plus tôt, elle aurait la forme d'il y a deux images.
        if (posee!=nv || autreForme(forme,la)) { auto p=coucher(*v,la,1024,384);if (!p.rgba.empty()) { pose=std::move(p);posee=nv;forme=la;pose_no++; } }
        a.montrer(d,pose,pose_no,la.g(),la.h(),la.l(),la.t(),alpha); }
    } catch (...) {}
}
void arreter() { fin=true;if (peintre.joinable()) peintre.join();if (annuaire.joinable()) annuaire.join();if (cartographe.joinable()) cartographe.join(); }
// Un numéro vide est refusé par VISE sans conséquence.
void debrancher(const vise_host_api_v1* h) { h->unregister_hud(h->ctx,ecran);h->unregister_tick(h->ctx,passage);h->unsubscribe_event(h->ctx,evEtat);h->unsubscribe_event(h->ctx,evListe);h->unsubscribe_event(h->ctx,evRoute);h->unsubscribe_event(h->ctx,evBord);h->unsubscribe_event(h->ctx,evSignal);h->unsubscribe_event(h->ctx,evBasses);h->unsubscribe_event(h->ctx,evAudio);ecran=passage=evEtat=evListe=evRoute=evBord=evSignal=evBasses=evAudio={}; }
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1* h,vise_plugin_info_v1* info) {
    if (!h || !info || h->abi_major!=1 || h->abi_minor<10 || h->size<offsetof(vise_host_api_v1,unregister_hud)+sizeof(h->unregister_hud)) return VISE_ERR_ABI_MISMATCH;
    *info={sizeof *info,1,10,sv("Virtualcockpit++"),sv("0.1"),sv("Virtualcockpit++")};api=h;vise_target_image_info_v1 im{sizeof im};if (h->target_image(h->ctx,&im)!=VISE_OK) return VISE_ERR_UNAVAILABLE;
    base=im.base_address;if (lu<uint32_t>(base+lu<uint32_t>(base+0x3C)+0x50)!=Taille) { note("cette version du jeu n'est pas connue, le mod reste éteint.",VISE_LOG_ERROR);return VISE_ERR_UNAVAILABLE; }
    bool ok=h->subscribe_event(h->ctx,sv("cockpit.etat"),etat,nullptr,&evEtat)==VISE_OK && h->subscribe_event(h->ctx,sv("cockpit.liste"),liste,nullptr,&evListe)==VISE_OK && h->subscribe_event(h->ctx,sv("cockpit.route"),route,nullptr,&evRoute)==VISE_OK && h->subscribe_event(h->ctx,sv("cockpit.bord"),bord,nullptr,&evBord)==VISE_OK && h->subscribe_event(h->ctx,sv("cockpit.signal"),consigne,nullptr,&evSignal)==VISE_OK && h->subscribe_event(h->ctx,sv("mtx.bandeau"),bandeau,nullptr,&evBasses)==VISE_OK && h->subscribe_event(h->ctx,sv("mtx.audio"),audio,nullptr,&evAudio)==VISE_OK
        && h->register_tick(h->ctx,tic,nullptr,&passage)==VISE_OK && h->register_hud(h->ctx,dessiner,nullptr,&ecran)==VISE_OK;
    if (!ok) { debrancher(h);return VISE_ERR_UNAVAILABLE; }
    try { peintre=std::thread(peindre);annuaire=std::thread(ecouter);cartographe=std::thread(cartographier); } catch (...) { arreter();debrancher(h);return VISE_ERR_UNAVAILABLE; }
    const vise_hook_desc_v1 k{sizeof k,0,Viser,(void*)viser,(void**)&viserJeu,ViserDebut,sizeof ViserDebut,0};
    if (auto r=h->register_hook(h->ctx,&k,&crochet);r!=VISE_OK) { viserJeu=nullptr;note("le dessin du compteur d'origine ne peut pas être arrêté ("+std::to_string(int(r))+") : le nôtre reste posé par-dessus.",VISE_LOG_ERROR); }
    for (int i=0;i<6;i++) {   // tous ou aucun : à moitié, le jeu recevrait des réponses contradictoires. Tant qu'il en manque un, suivreMains ne fait rien.
        const vise_hook_desc_v1 k{sizeof k,0,Gestes[i].rva,Gestes[i].vers,(void**)&geste[i],Gestes[i].debut,sizeof Gestes[i].debut,0};
        if (auto r=h->register_hook(h->ctx,&k,&crochets[i]);r!=VISE_OK) { geste[i]=nullptr;note("le geste du téléphone ne peut pas être retiré ("+std::to_string(i)+", "+std::to_string(int(r))+") : il reste au jeu.",VISE_LOG_ERROR); }
    }
    note("prêt.");return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* h) { mainsPrises=false;try { suivreMini(true); } catch (...) {}try { suivreDirection(true); } catch (...) {}try { suivreTitres(true); } catch (...) {}try { suivreEncadre(true); } catch (...) {}debrancher(h);arreter(); }
