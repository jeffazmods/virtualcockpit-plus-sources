#pragma once
#include "monde.h"
// Les 10 icônes de position, comme celles des vrais GPS. L'avant est vers le haut ; unités du cockpit, centre en (0, 0).
// Les véhicules sont des tranches empilées du sol au toit : vus de l'arrière en relief, vus d'en haut sur une carte à plat.
class Curseur {
    using G=Gdiplus::Graphics;using C=Gdiplus::Color;using P=Gdiplus::GraphicsPath;using F=Gdiplus::PointF;
    G& g;const float t,s;   // ce qu'on voit d'une longueur, et d'une hauteur
    static C col(uint32_t c,int a=255) { return C(BYTE(a),(c>>16)&255,(c>>8)&255,c&255); }
    static void coque(P& p,float l,float a,float b,float avant,float arriere) {   // l : demi-largeur ; a, b : avant et arrière ; avant, arriere : part de la largeur qui reste aux bouts
        const float h=b-a;F q[]{{0,a},{l*avant*.7f,a+h*.02f},{l*(.35f+.65f*avant),a+h*.10f},{l,a+h*.26f},{l,a+h*.74f},{l*(.35f+.65f*arriere),b-h*.05f},{l*arriere*.7f,b-h*.005f},{0,b},{-l*arriere*.7f,b-h*.005f},{-l*(.35f+.65f*arriere),b-h*.05f},{-l,a+h*.74f},{-l,a+h*.26f},{-l*(.35f+.65f*avant),a+h*.10f},{-l*avant*.7f,a+h*.02f}};
        p.AddClosedCurve(q,14,.42f);
    }
    void tranche(const P& p,float z,uint32_t c,int a=255) { auto m=g.Save();g.TranslateTransform(0,-z*s);g.ScaleTransform(1,t);Gdiplus::SolidBrush b(col(c,a));g.FillPath(&b,&p);g.Restore(m); }
    void bloc(float x,float y,float l,float L,float z,uint32_t c,int a=255) { P p;p.AddRectangle(Gdiplus::RectF(x-l/2,y-L/2,l,L));tranche(p,z,c,a); }
    void deux(float x,float y,float l,float L,float z,uint32_t c) { bloc(x,y,l,L,z,c);bloc(-x,y,l,L,z,c); }
    template<class T> static void monter(float z0,float z1,T f) { for (float z=z0;z<z1+.01f;z+=.4f) f(z,(z-z0)/(z1-z0)); }
    void ombre(float l,float a,float b) { for (int i=6;i>0;i--) { P p;coque(p,l+i*1.3f,a-i*1.3f,b+i*1.3f,.8f,.8f);tranche(p,0,0,14); } }
    void roues(float x,float av,float ar,float l,float L,float h) { monter(0,h,[&](float z,float k) { const uint32_t c=k>.9f ? 0x2A2E34 : 0x14161A;deux(x,av,l,L,z,c);deux(x,ar,l,L,z,c); }); }
    // Caisse de z0 à z1, vitres jusqu'à z2, toit : tout ce que les quatre voitures ont en commun.
    struct Auto { float l,a,b,z0,z1,va,vb,vl,ta,tb,tl,z2,av,ar;uint32_t c; };
    void voiture(const Auto& v) {
        ombre(v.l,v.a,v.b);const float L=v.b-v.a;roues(v.l-2.6f,v.a+L*.2f,v.b-L*.2f,5,12,v.z0+3);
        monter(v.z0,v.z1,[&](float z,float k) {
            P p;coque(p,v.l*(1-.05f*k*k),v.a+k*1.2f,v.b-k*.8f,v.av,v.ar);tranche(p,z,k<.12f ? 0x101215 : melange(melange(v.c,0,.45f),v.c,k));
            if (k>.50f && k<.80f) deux(v.l*.66f,v.b-1.6f-k*.6f,v.l*.44f,2.6f,z,0xFF2B2B);if (k>.18f && k<.45f) bloc(0,v.b-1.f,v.l*.62f,2,z,0xE9EDF2);if (k>.55f && k<.8f) deux(v.l*.62f,v.a+3.4f,v.l*.34f,3,z,0xFFF4D0);
        });
        { P p;coque(p,v.l*.80f,v.a+3,v.b-3,v.av,v.ar);tranche(p,v.z1,melange(v.c,0xFFFFFF,.16f)); }
        monter(v.z1,v.z2,[&](float z,float k) { auto e=[&](float a,float b) { return a+(b-a)*k; };P p;coque(p,e(v.vl,v.tl),e(v.va,v.ta),e(v.vb,v.tb),.86f,.9f);tranche(p,z,k>.86f ? melange(v.c,0,.12f) : melange(0x0C1016,0x3A4756,k)); });
        P p;coque(p,v.tl*.96f,v.ta+.6f,v.tb-.6f,.86f,.9f);tranche(p,v.z2,v.c);P q;coque(q,v.tl*.6f,v.ta+2.5f,v.tb-4,.8f,.8f);tranche(q,v.z2,0xFFFFFF,46);
    }
    // Une forme plate avec de l'épaisseur : tranche sombre, puis dessus à deux facettes et liseré blanc.
    void fleche(const std::vector<F>& gauche,const std::vector<F>& tout,uint32_t c) {
        using namespace Gdiplus;P p,m;p.AddPolygon(tout.data(),int(tout.size()));m.AddPolygon(gauche.data(),int(gauche.size()));auto bord=[&](float z,uint32_t k,int a,float e) { auto y=g.Save();g.TranslateTransform(0,-z*s);g.ScaleTransform(1,t);Pen q(col(k,a),e);q.SetLineJoin(LineJoinRound);g.DrawPath(&q,&p);g.Restore(y); };
        for (int i=5;i>0;i--) bord(0,0,16,6+i*2.6f);monter(0,7,[&](float z,float) { bord(z,melange(c,0,.55f),255,6);tranche(p,z,melange(c,0,.55f)); });bord(7,0xFFFFFF,255,6);tranche(p,7,melange(c,0,.12f));tranche(m,7,melange(c,0xFFFFFF,.38f));
    }
public:
    static constexpr int Nombre=10;static constexpr float Cote=104;   // l'image est un carré de ce côté
    Curseur(G& q,bool relief) : g(q),t(relief ? .62f : 1.f),s(relief ? .85f : 0.f) {}
    void peindre(int i,uint32_t accent) {
        using namespace Gdiplus;const uint32_t noir=0x14161A;
        if (i==1) fleche({{0,-30},{0,13},{-23,24}},{{0,-30},{23,24},{0,13},{-23,24}},0x1A73E8);
        if (i==2) {   // le point et son faisceau
            P f;f.AddPie(-46.f,-46.f,92.f,92.f,-122.f,64.f);auto m=g.Save();g.ScaleTransform(1,t);{ P r;r.AddEllipse(-46.f,-46.f,92.f,92.f);PathGradientBrush b(&r);b.SetCenterPoint(F(0,0));b.SetCenterColor(col(0x4285F4,215));C z=col(0x4285F4,0);int n=1;b.SetSurroundColors(&z,&n);g.FillPath(&b,&f); }SolidBrush h(col(0x4285F4,50));g.FillEllipse(&h,-25.f,-25.f,50.f,50.f);g.Restore(m);
            const float z=s*4;for (int k=4;k>0;k--) { SolidBrush o(C(18,0,0,0));g.FillEllipse(&o,-15.f-k,-14.f-k,30.f+2*k,30.f+2*k); }SolidBrush w(col(0xFFFFFF)),b(col(0x4285F4)),l(col(0xFFFFFF,70));g.FillEllipse(&w,-15.5f,-15.5f-z,31.f,31.f);g.FillEllipse(&b,-11.5f,-11.5f-z,23.f,23.f);g.FillEllipse(&l,-7.5f,-9.f-z,11.f,8.f);
        }
        if (i==3) fleche({{0,-27},{0,-6},{-15,25},{-25,20}},{{0,-27},{25,20},{15,25},{0,-6},{-15,25},{-25,20}},accent);
        if (i==4) voiture({14,-31,31,3.5f,12,-12,23,12.4f,-3,14,9.6f,20,.72f,.84f,0xE53935});
        if (i==5) voiture({15.5f,-30,30,5,16,-14,28,14.2f,-6,25,11.6f,27,.84f,.92f,0x2F7DE1});
        if (i==6) {   // la benne, puis la cabine devant
            voiture({15.5f,-34,34,5,15,-16,8,14,-9,4,11,26,.86f,.96f,0x3F9D4F});const uint32_t c=0x3F9D4F;monter(15,18,[&](float z,float k) { const uint32_t q=melange(melange(c,0,.18f),c,k);deux(13,20,2.6f,24,z,q);bloc(0,9,28,2,z,q);bloc(0,32,28,2.2f,z,q); });
            bloc(0,20.5f,23,21,15,0x1B2A1E);bloc(0,20.5f,1,21,15,0x2C4030);bloc(-6,20.5f,1,21,15,0x2C4030);bloc(6,20.5f,1,21,15,0x2C4030);monter(15,18,[&](float z,float k) { bloc(0,32,28,2.2f,z,melange(melange(c,0,.18f),c,k)); });
        }
        if (i==7) {   // basse et large, avec un aileron
            voiture({16,-32,31,2.5f,9.5f,-9,20,12.5f,-1,8,8.4f,15.5f,.58f,.92f,accent});monter(9.5f,14,[&](float z,float) { deux(9,27,2,3,z,noir); });monter(14,15.6f,[&](float z,float k) { bloc(0,28,30,5,z,k>.7f ? accent : melange(accent,0,.45f)); });
        }
        if (i==8) {   // la moto et son pilote
            ombre(8,-27,27);monter(0,11,[&](float z,float k) { const float h=std::sqrt(max(0.f,1-(2*k-1)*(2*k-1)));bloc(0,-20,5,5+10*h,z,noir);bloc(0,20,6,5+10*h,z,noir); });monter(6,14,[&](float z,float k) { P p;coque(p,5.4f,-17,18,.6f,.6f);tranche(p,z,melange(melange(accent,0,.5f),accent,k)); });
            monter(11,14,[&](float z,float) { bloc(0,24,6,3,z,0xFF2B2B); });monter(15,16.6f,[&](float z,float) { bloc(0,-12,25,2.6f,z,0x2A2E34); });monter(8,15,[&](float z,float) { deux(6.4f,6,4.6f,15,z,0x23272E); });
            monter(14,25,[&](float z,float k) { P p;coque(p,7+3.4f*k,3-6*k,14-6*k,.9f,.8f);tranche(p,z,melange(0x1D2127,0x3A414B,k)); });monter(16,22,[&](float z,float k) { deux(11.f,-7+k*4,3.6f,11,z,0x2B3038); });
            for (float z=0;z<=11;z+=.4f) { const float r=5.8f*std::sqrt(max(0.f,1-(z/5.5f-1)*(z/5.5f-1)));P p;p.AddEllipse(-r,-2-r,2*r,2*r);tranche(p,25+z,melange(0xB9C0C8,0xFFFFFF,z/11)); }
        }
        if (i==9) {
            voiture({14,-31,31,3.5f,12,-12,23,12.4f,-3,14,9.6f,20,.72f,.84f,0xFFC107});for (int a=0;a<6;a++) for (int b=0;b<2;b++) if ((a+b)%2) bloc(-8.75f+a*3.5f,-20.f+b*3.5f,3.5f,3.5f,12.2f,noir);
            monter(20,25.5f,[&](float z,float k) { bloc(0,5,13,4,z,k>.88f ? 0xFFFFFF : k<.16f || k>.75f ? noir : 0xFFF3C4); });
        }
        if (i==10) {   // roues dehors, ailerons, nez fin
            ombre(14,-32,32);const uint32_t c=accent;monter(1.5f,3.5f,[&](float z,float k) { bloc(0,-32,31,5,z,k>.7f ? c : melange(c,0,.5f)); });monter(0,11,[&](float z,float k) { const float L=6+8*std::sqrt(max(0.f,1-(2*k-1)*(2*k-1)));deux(13,-20,6.5f,L,z,k>.8f ? 0x2E3238 : noir); });
            monter(2.5f,6,[&](float z,float k) { P p;coque(p,3.4f,-34,0,.6f,1);tranche(p,z,melange(melange(c,0,.5f),c,k));P q;coque(q,11.5f,-6,20,.6f,.6f);tranche(q,z,melange(melange(c,0,.6f),c,k)); });monter(6,10,[&](float z,float k) { P p;coque(p,5.2f-k,-16,26,.5f,.6f);tranche(p,z,melange(melange(c,0,.3f),c,k)); });
            { P p;p.AddEllipse(-3.6f,-7.f,7.2f,11.f);tranche(p,10,noir); }for (float z=0;z<=5;z+=.4f) { const float r=3.2f*std::sqrt(max(0.f,1-(z/5-.4f)*(z/5-.4f)));P p;p.AddEllipse(-r,-1.5f-r,2*r,2*r);tranche(p,9.5f+z,0xFFD54A); }
            monter(9,15,[&](float z,float k) { P p;coque(p,3.2f-1.4f*k,4,17,.7f,.4f);tranche(p,z,melange(c,0xFFFFFF,.10f*k)); });monter(0,12,[&](float z,float k) { const float L=6+9*std::sqrt(max(0.f,1-(2*k-1)*(2*k-1)));deux(13,19,8,L,z,k>.8f ? 0x2E3238 : noir); });
            monter(4,16,[&](float z,float k) { deux(11,30,1.6f,5,z,noir);if (k<.3f) bloc(0,30,4,2,z,0xFF2B2B); });monter(15,17.4f,[&](float z,float k) { bloc(0,30,25,6,z,k>.7f ? c : melange(c,0,.5f)); });
        }
    }
};
