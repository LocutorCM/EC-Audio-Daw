#include "VisualReferenceComponent.h"

namespace
{
const juce::Colour cyan(0xff00e5ff), pink(0xffff2d95), silver(0xffc7c7c7);
const juce::Colour dark(0xff202020), panelDark(0xff252525), cardDark(0xff1f1f1f);
const juce::Colour muted(0xff999999), white(0xfff4f4f4), line(0xff3a3a3a);
const juce::Colour accents[] { cyan, pink, juce::Colour(0xffffe600), juce::Colour(0xffa100ff), juce::Colour(0xff39ff88) };
}

VisualReferenceComponent::VisualReferenceComponent()
{
    setWantsKeyboardFocus(true);
    setSize(1440, 900);
}

void VisualReferenceComponent::text(juce::Graphics& g, const juce::String& value, juce::Rectangle<int> area,
                                    int size, juce::Colour colour, bool bold, juce::Justification justification)
{
    g.setColour(colour);
    g.setFont(juce::Font(juce::FontOptions((float)size).withStyle(bold ? "Bold" : "Regular")));
    g.drawText(value, area, justification, true);
}

void VisualReferenceComponent::panel(juce::Graphics& g, juce::Rectangle<int> area, juce::Colour colour)
{
    g.setColour(colour);
    g.fillRoundedRectangle(area.toFloat(), 8.0f);
    g.setColour(line);
    g.drawRoundedRectangle(area.toFloat(), 8.0f, 1.0f);
}

void VisualReferenceComponent::button(juce::Graphics& g, juce::Rectangle<int> area,
                                      const juce::String& label, juce::Colour colour, bool active)
{
    g.setColour(colour);
    g.fillRoundedRectangle(area.toFloat(), 5.0f);
    g.setColour(active ? colour.brighter(0.25f) : juce::Colour(0xff111111));
    g.drawRoundedRectangle(area.toFloat(), 5.0f, 1.0f);
    text(g, label, area.reduced(4, 1), 11, (colour == cyan || colour == silver) ? juce::Colours::black : white,
         true, juce::Justification::centred);
}

void VisualReferenceComponent::card(juce::Graphics& g, juce::Rectangle<int> area,
                                    const juce::String& icon, const juce::String& title,
                                    const juce::String& description, juce::Colour accent, bool selected)
{
    panel(g, area, selected ? juce::Colour(0xff1a2e33) : cardDark);
    g.setColour(selected ? cyan : line);
    g.drawRoundedRectangle(area.toFloat(), 9.0f, selected ? 2.0f : 1.0f);
    auto iconArea = area.withHeight(76).reduced(10, 9);
    g.setColour(accent.withAlpha(0.22f));
    g.fillRoundedRectangle(iconArea.toFloat(), 7.0f);
    text(g, icon, iconArea, 31, accent, true, juce::Justification::centred);
    text(g, title, { area.getX()+12, area.getY()+91, area.getWidth()-24, 20 }, 12, white, true);
    text(g, description, { area.getX()+12, area.getY()+114, area.getWidth()-24, area.getHeight()-120 }, 10, muted);
}

void VisualReferenceComponent::drawTopBar(juce::Graphics& g, int w, int h, const juce::String& subtitle)
{
    juce::ColourGradient chrome(juce::Colour(0xffe2e2e2), 0, 0, juce::Colour(0xffa9a9a9), 0, 56, false);
    g.setGradientFill(chrome);
    g.fillRect(0, 0, w, 56);
    const juce::Colour traffic[] { juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840) };
    for (int i=0;i<3;++i) { g.setColour(traffic[i]); g.fillEllipse(13.0f+i*18.0f, 21.0f, 12.0f, 12.0f); }
    text(g, "EC Audio 29", { 76, 14, 120, 27 }, 14, juce::Colour(0xff202020), true);
    text(g, "— " + subtitle, { 196, 16, 260, 24 }, 12, juce::Colour(0xff555555));
    g.setColour(juce::Colour(0xff888888));
    g.drawHorizontalLine(55, 0.0f, (float)w);
}

void VisualReferenceComponent::drawProjectScreen(juce::Graphics& g, int w, int h)
{
    drawTopBar(g, w, h, "Seleccionar Proyecto");
    const int footerY = h - 64;
    g.setColour(juce::Colour(0xff1e1e1e)); g.fillRect(0,56,w,36);
    const juce::String tabs[] { "Nuevo Proyecto", "Recientes", "Plantillas", "Abrir..." };
    for (int i=0;i<4;++i) button(g, { 14+i*145, 61, 137, 26 }, tabs[i], projectTab==i ? cyan : juce::Colour(0xff303030), projectTab==i);

    const int sidebarW=210, detailW=230;
    g.setColour(panelDark); g.fillRect(0,92,sidebarW,footerY-92);
    text(g,"CREAR",{16,108,180,18},10,muted,true);
    const juce::String side[] { "▣  Vacío", "♫  Audio", "♬  Beats / Hip-Hop", "▤  Electrónica", "♬  Rock / Banda", "◉  Podcast", "RECIENTES", "☆  Favoritos", "☁  iCloud Drive", "▣  En mi Mac" };
    for(int i=0;i<10;++i) text(g,side[i],{16,134+i*34,185,24},11,(i==selectedTemplate && i<6)?cyan:white,i==selectedTemplate && i<6);
    text(g,"EC Audio 29  ·  Versión 29.1",{16,footerY-75,185,18},10,muted,true);
    text(g,"Motor: Core Audio",{16,footerY-54,185,16},9,muted);

    g.setColour(panelDark); g.fillRect(w-detailW,92,detailW,footerY-92);
    text(g,"DETALLES DEL PROYECTO",{w-detailW+15,108,detailW-30,20},10,muted,true);
    const juce::String names[] { "Proyecto Vacío","Grabación de Audio","Beats / Hip-Hop","Electrónica","Rock / Banda","Podcast" };
    const juce::String icons[] { "▣","MIC","DRM","SYN","GTR","POD" };
    const juce::String desc[] { "Empieza desde cero con 1 pista de audio. Ideal para grabar voz o guitarra.",
        "8 pistas de audio listas para grabar una banda completa.","Drums, bajo 808, pads y 4 pistas de voz.",
        "Sintetizadores, drums electrónicos y sidechain.","Batería, bajo, guitarras y voz.","2 micrófonos, intro y compresión de voz." };
    text(g,icons[selectedTemplate],{w-detailW+16,145,detailW-32,78},35,cyan,true,juce::Justification::centred);
    text(g,names[selectedTemplate],{w-detailW+16,232,detailW-32,24},14,white,true);
    text(g,desc[selectedTemplate],{w-detailW+16,260,detailW-32,68},11,muted);
    const juce::String details[] { "Pistas     1 pista","Tempo      120 BPM","Tonalidad  Do mayor","Compás     4/4","Frecuencia 44.1 kHz" };
    for(int i=0;i<5;++i) text(g,details[i],{w-detailW+16,345+i*27,detailW-32,20},10,white);
    button(g,{w-detailW+15,footerY-84,detailW-30,34},"Crear Proyecto  →",cyan,true);
    button(g,{w-detailW+15,footerY-43,detailW-30,30},"Abrir Existente...",juce::Colour(0xff444444));

    const int contentX=sidebarW+20, contentW=w-sidebarW-detailW-40;
    if(projectTab==1)
    {
        text(g,"Proyectos Recientes",{contentX,111,contentW,24},16,white,true);
        const juce::String recent[] {"Mi Canción 1     En mi Mac / EC Audio       Hace 2 h     8 pistas",
            "Beat Trap 140    iCloud Drive / Beats      Ayer         12 pistas",
            "Podcast Ep. 12   En mi Mac / Podcast       Hace 3 días  3 pistas",
            "Cover Rock       En mi Mac / Rock          Hace 1 sem   10 pistas",
            "Demo Voz         iCloud Drive / Demos      Hace 2 sem   1 pista",
            "Electrónica 128  En mi Mac / Electrónica   Hace 3 sem   16 pistas"};
        for(int i=0;i<6;++i){panel(g,{contentX,148+i*66,contentW,56});text(g,recent[i],{contentX+14,158+i*66,contentW-28,34},11,white,i==0);}
    }
    else if(projectTab==3)
    {
        text(g,"Abrir Proyecto Existente",{contentX,210,contentW,30},18,white,true,juce::Justification::centred);
        text(g,"Busca un proyecto EC Audio o un archivo de audio en tu Mac.",{contentX+10,250,contentW-20,42},12,muted,false,juce::Justification::centred);
        button(g,{contentX+contentW/2-90,315,180,38},"Examinar...",silver);
    }
    else
    {
        text(g,projectTab==2?"Plantillas de proyecto":"Empezar rápido",{contentX,108,contentW,24},15,white,true);
        const int gap=12, cw=(contentW-gap*2)/3, ch=158;
        const juce::String cardIcons[] {"▣","MIC","DRM","SYN","GTR","POD"};
        const juce::String cardTitles[] {"Proyecto Vacío","Grabación de Audio","Beats / Hip-Hop","Electrónica","Rock / Banda","Podcast"};
        const juce::String cardDesc[] {"1 pista de audio. Empieza desde cero.","8 pistas listas para grabar.","Drums + 808 + 4 voces. 140 BPM.","Synths, drums y sidechain. 128 BPM.","Batería, bajo, guitarras y voz.","2 voces + intro + compresor."};
        for(int i=0;i<6;++i){int col=i%3,row=i/3;card(g,{contentX+col*(cw+gap),145+row*(ch+12),cw,ch},cardIcons[i],cardTitles[i],cardDesc[i],accents[i%5],selectedTemplate==i);}
        text(g,"OPCIONES DEL PROYECTO",{contentX,493,contentW,20},11,white,true);
        panel(g,{contentX,519,contentW,112});
        text(g,"NOMBRE DEL PROYECTO",{contentX+14,530,contentW/3,16},9,muted,true);
        text(g,projectName,{contentX+14,550,contentW/3,26},12,white,true);
        text(g,"TEMPO",{contentX+contentW/3,530,contentW/4,16},9,muted,true);
        text(g,"120 BPM",{contentX+contentW/3,550,contentW/4,26},12,white);
        text(g,"TONALIDAD",{contentX+contentW*2/3,530,contentW/4,16},9,muted,true);
        text(g,"Do mayor",{contentX+contentW*2/3,550,contentW/4,26},12,white);
        text(g,"Compás 4/4     ✓ Crear carpeta     ✓ Copiar audio al proyecto",{contentX+14,594,contentW-28,22},10,muted);
    }
    g.setColour(juce::Colour(0xff1a1a1a));g.fillRect(0,footerY,w,64);
    text(g,"Guardar en:  En mi Mac / EC Audio     ✓ Crear carpeta de proyecto",{16,footerY+18,w-600,26},11,white);
    button(g,{w-238,footerY+14,100,36},"Cancelar",juce::Colour(0xff3a3a3a));
    button(g,{w-128,footerY+14,112,36},"Crear",cyan,true);
}

void VisualReferenceComponent::drawTrackTypeScreen(juce::Graphics& g, int w, int h)
{
    g.fillAll(juce::Colour(0xff2b2b2b));
    const int ww=juce::jmin(760,w-36), hh=juce::jmin(760,h-32), x=(w-ww)/2, y=(h-hh)/2;
    g.setColour(juce::Colour(0xff2e2e2e));g.fillRoundedRectangle((float)x,(float)y,(float)ww,(float)hh,12.0f);
    g.setColour(juce::Colour(0xff111111));g.drawRoundedRectangle((float)x,(float)y,(float)ww,(float)hh,12.0f,1.0f);
    juce::Graphics::ScopedSaveState savedState(g);g.addTransform(juce::AffineTransform::translation((float)x,(float)y));
    drawTopBar(g,ww,hh,"Nueva Pista");
    text(g,"Seleccionar tipo de pista",{22,68,ww-44,26},16,white,true);
    text(g,"¿Qué quieres grabar o tocar? Elige un tipo, como en Logic Pro X.",{22,96,ww-44,22},11,muted);
    const juce::String titles[] {"Audio","Instrumento de software","Drummer","MIDI externo"};
    const juce::String icons[] {"MIC","KEYS","DRUM","MIDI"};
    const juce::String desc[] {"Grabar voz, guitarra, bajo, etc.","Tocar synths y pianos con teclado MIDI","Batería automática que toca por ti","Controlar un synth o teclado físico"};
    const int gap=10,cw=(ww-44-gap*3)/4;
    for(int i=0;i<4;++i)card(g,{22+i*(cw+gap),132,cw,138},icons[i],titles[i],desc[i],accents[i],selectedTrackType==i);
    const juce::Colour accent=accents[selectedTrackType];
    panel(g,{22,284,ww-44,280},cardDark);
    text(g,titles[selectedTrackType]+"  ·  Entrada • Salida • Formato",{38,296,ww-76,22},13,accent,true);
    if(selectedTrackType==0)
    {
        text(g,"ENTRADA",{40,336,220,18},10,muted,true);panel(g,{40,358,300,34},juce::Colour(0xff111111));text(g,"Input 1 - Mic / Guitarra",{50,365,280,20},11,white);
        text(g,"SALIDA",{ww/2,336,220,18},10,muted,true);panel(g,{ww/2,358,300,34},juce::Colour(0xff111111));text(g,"Stereo Out",{ww/2+10,365,280,20},11,white);
        text(g,"FORMATO",{40,410,220,18},10,muted,true);button(g,{40,433,120,34},"Mono",cyan,true);button(g,{168,433,120,34},"Estéreo",juce::Colour(0xff111111));
        text(g,"ICONO DE PISTA",{ww/2,410,220,18},10,muted,true);button(g,{ww/2,433,300,34},"Micrófono  🎤",juce::Colour(0xff111111));
        text(g,"✓ Monitoreo activado     ✓ Preparada para grabar     □ Añadir EQ     □ Añadir compresor",{40,490,ww-80,22},10,white);
        panel(g,{40,520,ww-80,32},juce::Colour(0xff111111));text(g,"Audio 1 - Micrófono     Input 1 • Mono • Stereo Out",{52,526,ww-104,20},10,cyan,true);
    }
    else
    {
        text(g,selectedTrackType==1?"Instrumento: Grand Piano  ·  Biblioteca EC Audio":
             selectedTrackType==2?"Estilo: Rock  ·  Baterista: Kyle":
             "Dispositivo MIDI: Teclado MIDI USB  ·  Canal: Todos",
             {40,350,ww-80,32},12,white,true);
        text(g,selectedTrackType==1?"Se creará una pista MIDI con el instrumento seleccionado.":
             selectedTrackType==2?"Pista de batería automática; la edición de Drummer no está implementada en esta vista.":
             "La conexión MIDI se muestra como referencia visual.",
             {40,395,ww-80,42},11,muted);
    }
    text(g,"Número de pistas:  1     2     4     8      ✓ Abrir biblioteca al crear",{24,580,ww-48,22},10,muted);
    g.setColour(juce::Colour(0xff1a1a1a));g.fillRect(0,hh-64,ww,64);
    text(g,"Crear en:  Al final",{18,hh-45,ww/2,24},11,white);
    button(g,{ww-230,hh-50,96,34},"Cancelar",juce::Colour(0xff3a3a3a));
    button(g,{ww-126,hh-50,108,34},"Crear Pista  →",cyan,true);
}

void VisualReferenceComponent::drawDawScreen(juce::Graphics& g, int w, int h)
{
    g.fillAll(juce::Colour(0xff24262b));
    g.setColour(juce::Colour(0xffd8dbe1));g.fillRect(0,0,w,60);
    const juce::Colour traffic[] {juce::Colour(0xffff5f57),juce::Colour(0xffffbd2e),juce::Colour(0xff28c840)};
    for(int i=0;i<3;++i){g.setColour(traffic[i]);g.fillEllipse(12.0f+i*18.0f,13.0f,11.0f,11.0f);}
    text(g,"EC AUDIO 29",{12,31,115,20},11,juce::Colour(0xff343840),true);
    const juce::String transport[] {"|◀","◀","■","▶","●"};
    for(int i=0;i<5;++i)button(g,{145+i*37,14,33,32},transport[i],i==3?juce::Colour(0xff008b9c):i==4?pink:juce::Colour(0xff59606b));
    g.setColour(juce::Colour(0xff171a20));g.fillRoundedRectangle(340,6,320,48,5);
    text(g,"001  1  1       120 BPM",{350,13,300,30},20,cyan,true);
    button(g,{w-390,15,94,30},"AJUSTES",juce::Colour(0xff51545a));
    button(g,{w-286,15,94,30},"MIXER  (X)",juce::Colour(0xff51545a));
    button(g,{w-182,15,78,30},"INICIO",juce::Colour(0xff51545a));
    button(g,{w-96,15,84,30},"AYUDA",juce::Colour(0xff51545a));

    const int leftW=235, mixerH=220, mixerTop=h-mixerH;
    g.setColour(juce::Colour(0xff25252b));g.fillRect(0,60,leftW,h-60);
    text(g,"INSPECTOR",{14,72,leftW-28,22},11,white,true);
    panel(g,{9,105,leftW-18,110},juce::Colour(0xff202026));
    text(g,"Pasaje",{20,116,180,18},12,white,true);
    text(g,"Nombre       Cuantizar: No",{20,144,195,16},9,muted);
    text(g,"Transposición       Afinación",{20,165,195,16},9,muted);
    panel(g,{9,224,leftW-18,92},juce::Colour(0xff202026));
    text(g,"Pista",{20,236,180,18},12,white,true);
    text(g,"Audio 1     Modo: Estéreo",{20,263,195,16},9,muted);
    text(g,"Entrada y salida",{20,284,195,16},9,muted);
    text(g,"INSERT FX",{14,330,200,18},10,cyan,true);
    for(int i=0;i<5;++i){panel(g,{10,354+i*30,leftW-20,25});text(g,"Insert "+juce::String(i+1)+"     Empty",{18,358+i*30,leftW-36,17},9,muted);}
    const int cx=leftW, cw=w-leftW;
    g.setColour(juce::Colour(0xff2c2f35));g.fillRect(cx,60,cw,mixerTop-60);
    g.setColour(juce::Colour(0xff3a3d44));g.fillRect(cx,60,cw,32);
    text(g,"PISTAS     FUNCIONES     VISUALIZACIÓN",{cx+14,68,330,18},10,white,true);
    text(g,"NOMBRE DE PISTA",{cx+12,103,145,18},9,muted,true);
    g.setColour(juce::Colour(0xff393c43));g.fillRect(cx+148,96,cw-148,28);
    for(int i=0;i<32;++i){int xx=cx+148+i*(cw-148)/32;g.setColour(i%4==0?juce::Colour(0xff686e78):juce::Colour(0xff41464f));g.drawVerticalLine(xx,96,(float)(mixerTop-2));if(i<16)text(g,juce::String(i+1),{xx+4,102,24,16},8,white);}
    for(int i=0;i<5;++i){int yy=124+i*juce::jmax(65,(mixerTop-124)/5);g.setColour(i%2?juce::Colour(0xff2a2d33):juce::Colour(0xff292c32));g.fillRect(cx,yy,cw,juce::jmax(58,(mixerTop-124)/5));text(g,i==0?"Audio 1":"Audio "+juce::String(i+1),{cx+10,yy+9,125,20},10,white,true);text(g,"M     S     R     I",{cx+10,yy+34,125,18},9,muted);g.setColour(cyan.withAlpha(0.14f));g.fillRoundedRectangle((float)(cx+160),(float)(yy+7),(float)(cw-180),42,4);g.setColour(cyan.withAlpha(0.65f));for(int x=cx+170;x<cx+cw-30;x+=8){float v=8.0f+(float)((x*17)%26);g.drawVerticalLine(x,(float)(yy+28-v),(float)(yy+28+v));}}
    g.setColour(juce::Colour(0xff292c32));g.fillRect(cx,mixerTop,cw,mixerH);
    text(g,"MEZCLADOR",{cx+12,mixerTop+8,180,18},10,white,true);
    for(int i=0;i<7;++i){int xx=cx+12+i*125;panel(g,{xx,mixerTop+30,116,mixerH-40},juce::Colour(0xff383c44));text(g,i==6?"Stereo Out":"Audio "+juce::String(i+1),{xx+5,mixerTop+37,106,18},9,white,true);g.setColour(juce::Colour(0xff22252b));g.fillRoundedRectangle((float)(xx+54),(float)(mixerTop+65),8.0f,(float)(mixerH-105),3);g.setColour(juce::Colour(0xffd0d4dc));g.fillRoundedRectangle((float)(xx+49),(float)(mixerTop+105),18,8,2);text(g,"M     S     R",{xx+6,mixerTop+mixerH-28,105,14},8,muted);}
    text(g,"Vista de referencia · Los controles de audio aún no están conectados",{cx+10,h-18,cw-20,14},9,muted);
}

void VisualReferenceComponent::drawMixer(juce::Graphics& g, int w, int h)
{
    g.fillAll(juce::Colour(0xff202020));
    drawTopBar(g,w,h,"Mixer");
    g.setColour(juce::Colour(0xff1e1e1e));g.fillRect(0,56,w,42);
    const juce::String filters[] {"Todas","Audio","Aux","Master"};
    for(int i=0;i<4;++i)button(g,{14+i*82,63,76,28},filters[i],i==0?cyan:juce::Colour(0xff333333));
    button(g,{w-160,63,146,28},"+ Añadir pista",pink);
    text(g,"MEZCLADOR",{16,111,220,24},14,white,true);
    const int n=juce::jmin(8,juce::jmax(5,(w-40)/132));
    const int gap=8, stripW=(w-32-(n-1)*gap)/n;
    for(int i=0;i<n;++i)
    {
        const int x=16+i*(stripW+gap);
        panel(g,{x,148,stripW,h-180},juce::Colour(0xff242424));
        const juce::Colour ac=accents[i%5];
        g.setColour(ac);g.fillRoundedRectangle((float)(x+8),158.0f,(float)(stripW-16),4.0f,2);
        text(g,i==n-1?"Stereo Out":i>=n-3?"Aux "+juce::String(i-(n-4)):"Audio "+juce::String(i+1),{x+8,170,stripW-16,20},11,white,true,juce::Justification::centred);
        text(g,"Input 1-2",{x+8,194,stripW-16,16},9,muted,false,juce::Justification::centred);
        for(int slot=0;slot<5;++slot){g.setColour(juce::Colour(0xff171717));g.fillRoundedRectangle((float)(x+7),(float)(218+slot*28),(float)(stripW-14),23,3);text(g,slot==0?"Ajuste":slot==1?"Audio FX":slot==2?"Send":slot==3?"Salida":"Grupo",{x+12,221+slot*28,stripW-24,16},8,slot==1?ac:muted);}
        g.setColour(juce::Colour(0xff171717));g.fillEllipse((float)(x+stripW/2-17),380,34,34);
        // JUCE Graphics in this project version has no drawArc(); render a compact
        // illuminated knob scale with native ellipses and a pointer line instead.
        g.setColour(ac);
        for (int tick = 0; tick < 5; ++tick)
        {
            const float angle = juce::MathConstants<float>::pi * (1.15f + 0.175f * (float) tick);
            const float cx = (float) (x + stripW / 2) + std::cos(angle) * 15.0f;
            const float cy = 397.0f + std::sin(angle) * 15.0f;
            g.fillEllipse(cx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
        }
        const float pointerAngle = -0.75f;
        g.drawLine((float) (x + stripW / 2), 397.0f,
                   (float) (x + stripW / 2) + std::cos(pointerAngle) * 10.0f,
                   397.0f + std::sin(pointerAngle) * 10.0f, 2.0f);
        g.setColour(juce::Colour(0xff161616));g.fillRoundedRectangle((float)(x+stripW/2-5),425,10.0f,(float)(h-520),4);
        g.setColour(ac);g.fillRoundedRectangle((float)(x+stripW/2-10),465,20,9,3);
        g.setColour(juce::Colour(0xff39ff88));g.fillRoundedRectangle((float)(x+stripW-20),426,5.0f,(float)(h-520),2);
        button(g,{x+8,h-74,stripW-16,24},"M     S     R     I",juce::Colour(0xff343434));
    }
    button(g,{w-110,14,94,28},"Cerrar  X",juce::Colour(0xff444444));
}

void VisualReferenceComponent::drawSettings(juce::Graphics& g, int w, int h)
{
    g.fillAll(juce::Colour(0x99000000));
    const int ww=juce::jmin(960,w-40),hh=juce::jmin(690,h-40),x=(w-ww)/2,y=(h-hh)/2;
    g.setColour(juce::Colour(0xff2e2e2e));g.fillRoundedRectangle((float)x,(float)y,(float)ww,(float)hh,10);
    g.setColour(line);g.drawRoundedRectangle((float)x,(float)y,(float)ww,(float)hh,10,1);
    juce::Graphics::ScopedSaveState savedState(g);g.addTransform(juce::AffineTransform::translation((float)x,(float)y));
    drawTopBar(g,ww,hh,"Ajustes");
    const juce::String tabs[] {"General","Audio","MIDI","Avanzado","Atajos"};
    for(int i=0;i<5;++i)button(g,{14+i*105,64,99,28},tabs[i],settingsTab==i?cyan:juce::Colour(0xff333333));
    g.setColour(panelDark);g.fillRect(0,102,210,hh-102);
    const juce::String side[] {"Audio","MIDI","Mezcla","Proyecto","Teclado","Rendimiento","Bibliotecas","Acerca de"};
    for(int i=0;i<8;++i)text(g,side[i],{18,122+i*39,176,25},11,i==settingsSection?cyan:white,i==settingsSection);
    text(g,settingsTab==1?"Dispositivos de Audio":"Preferencias Generales",{232,120,ww-260,26},16,white,true);
    text(g,"Dispositivo de entrada",{234,164,ww/2-30,18},10,muted,true);panel(g,{234,187,ww/2-36,36},juce::Colour(0xff111111));text(g,"Dispositivo del sistema",{246,195,ww/2-60,20},11,white);
    text(g,"Dispositivo de salida",{ww/2+10,164,ww/2-30,18},10,muted,true);panel(g,{ww/2+10,187,ww/2-28,36},juce::Colour(0xff111111));text(g,"Salida predeterminada",{ww/2+22,195,ww/2-52,20},11,white);
    text(g,"TAMAÑO DE BÚFER",{234,244,250,18},10,muted,true);panel(g,{234,267,ww-270,40});text(g,"128 muestras       44.1 kHz       24-bit",{248,277,ww-300,20},12,white);
    text(g,"MODO DE MONITOREO",{234,326,250,18},10,muted,true);button(g,{234,349,130,34},"Directo",cyan);button(g,{372,349,130,34},"Software",juce::Colour(0xff111111));
    text(g,"Compensación de latencia",{234,405,ww-270,18},10,muted,true);panel(g,{234,428,ww-270,36});text(g,"0.0 ms",{248,436,ww-300,20},11,white);
    text(g,"FRECUENCIA DE MUESTREO",{234,485,250,18},10,muted,true);button(g,{234,508,86,30},"44.1 kHz",cyan);button(g,{328,508,86,30},"48 kHz",juce::Colour(0xff111111));button(g,{422,508,86,30},"96 kHz",juce::Colour(0xff111111));
    text(g,"Procesamiento multihilo     ✓ Baja latencia     ✓ Motor de alta precisión",{234,558,ww-270,22},10,white);
    text(g,"Metrónomo     Cuenta atrás     Punch-In",{234,598,ww-270,22},10,muted);
    g.setColour(juce::Colour(0xff1a1a1a));g.fillRect(0,hh-52,ww,52);
    text(g,"Vista de ajustes · Valores ilustrativos, no representan dispositivos detectados",{16,hh-36,ww-260,20},9,muted);
    button(g,{ww-228,hh-42,96,30},"Restablecer",juce::Colour(0xff444444));
    button(g,{ww-124,hh-42,108,30},"Guardar",cyan,true);
}

void VisualReferenceComponent::paint(juce::Graphics& g)
{
    const int w=getWidth(),h=getHeight();
    if(screen==Screen::project) drawProjectScreen(g,w,h);
    else if(screen==Screen::trackType) drawTrackTypeScreen(g,w,h);
    else drawDawScreen(g,w,h);
    if(overlay==Overlay::mixer) drawMixer(g,w,h);
    else if(overlay==Overlay::settings) drawSettings(g,w,h);
    text(g,"EC AUDIO · VISUAL REFERENCE BUILD",{w-260,h-20,248,14},8,juce::Colour(0xff777777),false,juce::Justification::centredRight);
}

void VisualReferenceComponent::resized() {}

void VisualReferenceComponent::mouseDown(const juce::MouseEvent& e)
{
    const auto p=e.getPosition();const int w=getWidth(),h=getHeight();
    if(overlay==Overlay::settings)
    {
        const int x=(w-juce::jmin(960,w-40))/2,y=(h-juce::jmin(690,h-40))/2;
        if(p.x>x+juce::jmin(960,w-40)-145 && p.y>y+juce::jmin(690,h-40)-58){overlay=Overlay::none;}
        else if(p.y>y+60 && p.y<y+98){settingsTab=juce::jlimit(0,4,(p.x-x-14)/105);}
        else if(p.x<x+210 && p.y>y+102){settingsSection=juce::jlimit(0,7,(p.y-y-122)/39);}
        repaint();return;
    }
    if(overlay==Overlay::mixer)
    {
        if(p.x>w-175 && p.y<105){overlay=Overlay::none;mixerVisible=false;}
        repaint();return;
    }
    if(screen==Screen::project)
    {
        if(p.y>=56 && p.y<96){projectTab=juce::jlimit(0,3,(p.x-14)/145);repaint();return;}
        if(p.x>210 && p.x<w-230 && p.y>=145 && p.y<480 && projectTab!=1 && projectTab!=3)
        {
            const int cw=(w-210-230-40-24)/3,col=juce::jlimit(0,2,(p.x-230)/(cw+12)),row=juce::jlimit(0,1,(p.y-145)/170);
            selectedTemplate=juce::jlimit(0,5,row*3+col);repaint();return;
        }
        if((p.x>w-245 && p.y>h-160)||(p.x>w-140 && p.y>h-64)){screen=Screen::trackType;selectedTrackType=0;repaint();return;}
        if(p.x>w-245 && p.y>h-220 && p.y<h-160){screen=Screen::trackType;repaint();return;}
        if(p.y>h-64 && p.x>w-140){screen=Screen::trackType;repaint();return;}
    }
    else if(screen==Screen::trackType)
    {
        const int ww=juce::jmin(760,w-36),x=(w-ww)/2,y=(h-juce::jmin(760,h-32))/2;
        const int cw=(ww-44-30)/4;
        if(p.y>=y+132 && p.y<y+270){selectedTrackType=juce::jlimit(0,3,(p.x-x-22)/(cw+10));repaint();return;}
        const int hh=juce::jmin(760,h-32);
        if(p.y>=y+hh-64 && p.y<=y+hh && p.x>=x+ww-136){screen=Screen::daw;overlay=Overlay::none;repaint();return;}
        if(p.y>=y+hh-64 && p.y<=y+hh && p.x<x+ww-136){screen=Screen::project;repaint();return;}
    }
    else
    {
        if(p.x>w-400 && p.x<w-290 && p.y<58){overlay=Overlay::settings;repaint();return;}
        if(p.x>w-295 && p.x<w-185 && p.y<58){overlay=Overlay::mixer;mixerVisible=true;repaint();return;}
        if(p.x>w-185 && p.x<w-100 && p.y<58){screen=Screen::project;overlay=Overlay::none;repaint();return;}
    }
}

bool VisualReferenceComponent::keyPressed(const juce::KeyPress& key)
{
    if(key.getKeyCode()=='x'||key.getKeyCode()=='X')
    {
        if(overlay==Overlay::mixer){overlay=Overlay::none;mixerVisible=false;}
        else {overlay=Overlay::mixer;mixerVisible=true;}
        repaint();return true;
    }
    if(key.getKeyCode()==juce::KeyPress::escapeKey && overlay!=Overlay::none){overlay=Overlay::none;mixerVisible=false;repaint();return true;}
    return false;
}
