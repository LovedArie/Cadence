/* ---------- figures: original schematic drawings ---------- */
var REDUCE=false;
try{ REDUCE=window.matchMedia("(prefers-reduced-motion: reduce)").matches; }catch(e){}

function onC(hl,n){ return hl && hl.indexOf(n)>=0 ? " on" : (hl ? " off" : ""); }
function shp(hl,n){ return "shape"+(hl ? (hl.indexOf(n)>=0 ? " hi" : " dim") : ""); }
function lead(pts,tx,ty,text,anchor,hl,n){
  var d=pts.map(function(p,i){return (i?"L":"M")+p[0]+" "+p[1];}).join(" ");
  var c=onC(hl,n);
  return '<path class="ldr'+c+'" d="'+d+'"/><text class="flab'+c+'" x="'+tx+'" y="'+ty+'" text-anchor="'+anchor+'">'+text+'</text>';
}
function sOpen(w,h,label,cls){
  return '<svg viewBox="0 0 '+w+' '+h+'" class="fig'+(cls?" "+cls:"")+'" role="img" aria-label="'+label+'">';
}
function figure(svg,cap){
  return '<figure class="figwrap">'+svg+(cap?'<figcaption>'+cap+'</figcaption>':'')+'</figure>';
}

var FIG={};

/* ---- external anatomy ---- */
FIG.vulva=function(hl){
  var s=[sOpen(460,312,"Labelled diagram of the external female anatomy")];
  s.push('<ellipse class="'+shp(hl,'mons')+'" cx="180" cy="54" rx="74" ry="38" fill="var(--sunk)"/>');
  s.push('<ellipse class="'+shp(hl,'majora')+'" cx="134" cy="172" rx="38" ry="102" transform="rotate(-5 134 172)" fill="var(--sunk)"/>');
  s.push('<ellipse class="'+shp(hl,'majora')+'" cx="226" cy="172" rx="38" ry="102" transform="rotate(5 226 172)" fill="var(--sunk)"/>');
  s.push('<ellipse class="'+shp(hl,'minora')+'" cx="157" cy="178" rx="18" ry="76" transform="rotate(-3 157 178)" fill="var(--madder-soft)"/>');
  s.push('<ellipse class="'+shp(hl,'minora')+'" cx="203" cy="178" rx="18" ry="76" transform="rotate(3 203 178)" fill="var(--madder-soft)"/>');
  s.push('<path class="'+shp(hl,'hood')+'" d="M156 92 Q180 76 204 92 Q198 114 180 118 Q162 114 156 92 Z" fill="var(--sunk)"/>');
  s.push('<circle class="'+shp(hl,'glans')+'" cx="180" cy="112" r="8" fill="var(--madder)"/>');
  s.push('<ellipse class="'+shp(hl,'urethra')+'" cx="180" cy="154" rx="5" ry="3.5" fill="var(--ink-2)"/>');
  s.push('<ellipse class="'+shp(hl,'vag')+'" cx="180" cy="198" rx="22" ry="28" fill="var(--surface)"/>');
  s.push('<path class="'+shp(hl,'hymen')+'" d="M160 202 Q180 226 200 202" fill="none" stroke="var(--madder)" stroke-width="4"/>');
  s.push('<ellipse class="'+shp(hl,'per')+'" cx="180" cy="250" rx="22" ry="16" fill="var(--sunk)"/>');
  s.push('<circle class="'+shp(hl,'anus')+'" cx="180" cy="282" r="10" fill="var(--sunk)"/>');
  s.push(lead([[90,46],[112,52]],86,50,"Mons pubis","end",hl,"mons"));
  s.push(lead([[90,128],[108,148]],86,132,"Labia majora","end",hl,"majora"));
  s.push(lead([[90,214],[141,198]],86,218,"Labia minora","end",hl,"minora"));
  s.push(lead([[288,76],[252,76],[204,92]],292,80,"Clitoral hood","start",hl,"hood"));
  s.push(lead([[288,108],[244,108],[190,112]],292,112,"Clitoral glans","start",hl,"glans"));
  s.push(lead([[288,148],[248,148],[186,153]],292,152,"Urethral opening","start",hl,"urethra"));
  s.push(lead([[288,188],[254,188],[201,195]],292,192,"Vaginal opening","start",hl,"vag"));
  s.push(lead([[288,226],[248,226],[198,210]],292,230,"Hymen","start",hl,"hymen"));
  s.push(lead([[288,256],[242,256],[200,252]],292,260,"Perineum","start",hl,"per"));
  s.push(lead([[288,286],[240,286],[190,283]],292,290,"Anus","start",hl,"anus"));
  s.push("</svg>");
  return s.join("");
};

FIG.clitoris=function(){
  var s=[sOpen(460,252,"Diagram showing that most of the clitoris is internal")];
  s.push('<line x1="132" y1="24" x2="132" y2="238" stroke="var(--ink-2)" stroke-width="1.5" stroke-dasharray="5 4"/>');
  s.push('<text class="flab" x="128" y="20" text-anchor="end">skin surface</text>');
  s.push('<text class="flab" x="138" y="20" text-anchor="start">everything to the right is internal</text>');
  s.push('<path class="shape" d="M186 92 Q250 68 330 56" fill="none" stroke="var(--madder)" stroke-width="12" stroke-linecap="round"/>');
  s.push('<path class="shape" d="M186 92 Q250 116 330 132" fill="none" stroke="var(--madder)" stroke-width="12" stroke-linecap="round"/>');
  s.push('<ellipse class="shape" cx="246" cy="172" rx="56" ry="17" transform="rotate(-6 246 172)" fill="var(--madder-soft)"/>');
  s.push('<ellipse class="shape" cx="246" cy="210" rx="56" ry="17" transform="rotate(6 246 210)" fill="var(--madder-soft)"/>');
  s.push('<line x1="200" y1="191" x2="326" y2="191" stroke="var(--ink-2)" stroke-width="1.2" stroke-dasharray="4 4"/>');
  s.push('<path class="shape" d="M126 126 Q156 104 186 92" fill="none" stroke="var(--madder)" stroke-width="17" stroke-linecap="round"/>');
  s.push('<circle class="shape" cx="112" cy="134" r="15" fill="var(--madder)"/>');
  s.push(lead([[112,170],[112,150]],112,184,"Glans — the only visible part","middle"));
  s.push(lead([[196,124],[178,102]],200,128,"Body","start"));
  s.push(lead([[352,52],[338,54]],356,56,"Crura — two legs,","start"));
  s.push('<text class="flab" x="356" y="136" text-anchor="start">anchored to bone</text>');
  s.push(lead([[352,214],[300,212]],356,218,"Bulbs","start"));
  s.push(lead([[172,194],[206,191]],168,198,"vaginal canal","end"));
  s.push('<path d="M112 238 L112 244 L330 244 L330 238" fill="none" stroke="var(--ink-2)" stroke-width="1.2"/>');
  s.push('<text class="flab" x="221" y="238" text-anchor="middle">about 9–11 cm overall</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.pelvicFloor=function(){
  var s=[sOpen(430,256,"The pelvic floor seen from below, with its three openings")];
  s.push('<ellipse class="shape" cx="215" cy="126" rx="156" ry="104" fill="none" stroke="var(--line)" stroke-width="11"/>');
  s.push('<ellipse class="shape" cx="215" cy="126" rx="136" ry="86" fill="var(--ochre-soft)" stroke="var(--ochre)" stroke-width="2"/>');
  for(var i=-3;i<=3;i++){
    s.push('<path d="M'+(215+i*34)+' 44 Q'+(215+i*20)+' 126 '+(215+i*34)+' 208" fill="none" stroke="var(--ochre)" stroke-width="1" opacity="0.45"/>');
  }
  s.push('<circle class="shape" cx="215" cy="72" r="9" fill="var(--surface)" stroke="var(--ink-2)"/>');
  s.push('<ellipse class="shape" cx="215" cy="124" rx="14" ry="20" fill="var(--madder-soft)" stroke="var(--madder)"/>');
  s.push('<circle class="shape" cx="215" cy="186" r="17" fill="var(--sunk)" stroke="var(--ink-2)"/>');
  s.push(lead([[213,30],[213,20]],215,16,"front — pubic bone","middle"));
  s.push(lead([[213,232],[213,242]],215,252,"back — coccyx","middle"));
  s.push(lead([[246,68],[228,70]],250,72,"Urethra","start"));
  s.push(lead([[250,122],[230,122]],254,126,"Vagina","start"));
  s.push(lead([[250,186],[233,186]],254,190,"Rectum","start"));
  s.push(lead([[176,88],[140,100]],172,92,"Levator ani —","end"));
  s.push('<text class="flab" x="172" y="106" text-anchor="end">the muscular sling</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- internal anatomy ---- */
FIG.sagittal=function(hl){
  var s=[sOpen(470,304,"Side view of the pelvis showing how the organs stack")];
  s.push('<path d="M372 46 Q406 128 360 208" fill="none" stroke="var(--line)" stroke-width="15" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'floor')+'" d="M142 268 Q222 294 302 262" fill="none" stroke="var(--ochre)" stroke-width="8" stroke-linecap="round"/>');
  s.push('<path class="shape" d="M304 150 Q318 204 292 254" fill="none" stroke="var(--sunk)" stroke-width="28" stroke-linecap="round"/>');
  s.push('<ellipse class="shape" cx="110" cy="202" rx="22" ry="17" fill="var(--line)"/>');
  s.push('<path class="shape" d="M140 152 Q184 126 220 154 Q230 188 194 200 Q152 200 140 178 Z" fill="var(--accent-soft)" stroke="var(--accent)"/>');
  s.push('<path class="shape" d="M164 200 Q152 226 143 246" fill="none" stroke="var(--ink-2)" stroke-width="6" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'vag')+'" d="M250 218 Q200 250 154 260" fill="none" stroke="var(--madder-soft)" stroke-width="19" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'vag')+'" d="M250 218 Q200 250 154 260" fill="none" stroke="var(--madder)" stroke-width="1.2" stroke-dasharray="4 4"/>');
  s.push('<path class="'+shp(hl,'uterus')+'" d="M196 132 Q236 104 274 132 Q294 156 278 182 L256 202 Q216 196 198 168 Z" fill="var(--madder-soft)" stroke="var(--madder)"/>');
  s.push('<ellipse class="'+shp(hl,'cervix')+'" cx="264" cy="208" rx="18" ry="16" fill="var(--madder)"/>');
  s.push(lead([[96,138],[160,150]],92,142,"Bladder","end",hl,null));
  s.push(lead([[96,224],[106,214]],92,228,"Pubic bone","end",hl,null));
  s.push(lead([[96,258],[148,250]],92,262,"Urethra","end",hl,null));
  s.push(lead([[96,292],[182,264]],92,296,"Vagina","end",hl,"vag"));
  s.push(lead([[318,106],[286,106],[244,130]],322,110,"Uterus","start",hl,"uterus"));
  s.push(lead([[340,164],[318,174]],344,168,"Rectum","start",hl,null));
  s.push(lead([[322,228],[292,224],[280,210]],326,232,"Cervix","start",hl,"cervix"));
  s.push(lead([[322,288],[300,270]],326,292,"Pelvic floor","start",hl,"floor"));
  s.push('<text class="flab" x="386" y="34" text-anchor="middle">sacrum</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.frontal=function(hl){
  var s=[sOpen(460,296,"Front view of the uterus, tubes and ovaries")];
  s.push('<path class="'+shp(hl,'tubes')+'" d="M176 80 Q116 60 82 96" fill="none" stroke="var(--madder)" stroke-width="7" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'tubes')+'" d="M284 80 Q344 60 378 96" fill="none" stroke="var(--madder)" stroke-width="7" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'tubes')+'" d="M110 64 Q90 74 82 96" fill="none" stroke="var(--madder)" stroke-width="13" stroke-linecap="round"/>');
  s.push('<path class="'+shp(hl,'tubes')+'" d="M350 64 Q370 74 378 96" fill="none" stroke="var(--madder)" stroke-width="13" stroke-linecap="round"/>');
  [[82,96,-1],[378,96,1]].forEach(function(f){
    var x=f[0],y=f[1],d=f[2];
    [[-18,-12],[-22,-2],[-20,10],[-12,19],[-2,24]].forEach(function(o){
      s.push('<line class="'+shp(hl,'tubes')+'" x1="'+x+'" y1="'+y+'" x2="'+(x+o[0]*d)+'" y2="'+(y+o[1])+'" stroke="var(--madder)" stroke-width="2.5" stroke-linecap="round"/>');
    });
  });
  s.push('<ellipse class="'+shp(hl,'ovaries')+'" cx="64" cy="134" rx="27" ry="18" fill="var(--sunk)" stroke="var(--ink-2)"/>');
  s.push('<ellipse class="'+shp(hl,'ovaries')+'" cx="396" cy="134" rx="27" ry="18" fill="var(--sunk)" stroke="var(--ink-2)"/>');
  [[64,134],[396,134]].forEach(function(o){
    [[-10,-5,4],[6,3,5],[-2,6,3],[11,-4,3]].forEach(function(d){
      s.push('<circle class="'+shp(hl,'ovaries')+'" cx="'+(o[0]+d[0])+'" cy="'+(o[1]+d[1])+'" r="'+d[2]+'" fill="var(--accent-soft)" stroke="var(--accent)" stroke-width="1"/>');
    });
  });
  s.push('<path class="'+shp(hl,'uterus')+'" d="M176 76 L284 76 Q294 126 274 176 Q262 212 230 222 Q198 212 186 176 Q166 126 176 76 Z" fill="var(--madder-soft)" stroke="var(--madder)"/>');
  s.push('<path class="'+shp(hl,'endo')+'" d="M200 92 L260 92 L230 176 Z" fill="var(--madder)"/>');
  s.push('<path class="shape" d="M212 222 L248 222 L246 254 L214 254 Z" fill="var(--sunk)" stroke="var(--ink-2)"/>');
  s.push('<line x1="230" y1="224" x2="230" y2="254" stroke="var(--surface)" stroke-width="3"/>');
  s.push('<path class="shape" d="M206 254 L254 254 L262 288 L198 288 Z" fill="var(--madder-soft)" stroke="var(--madder)"/>');
  s.push(lead([[60,48],[122,66]],56,44,"Fallopian tube","start",hl,"tubes"));
  s.push(lead([[52,76],[66,90]],10,72,"Fimbriae","start",hl,"tubes"));
  s.push(lead([[30,166],[56,146]],26,170,"Ovary","start",hl,"ovaries"));
  s.push(lead([[230,62],[230,76]],230,56,"Fundus","middle",hl,"uterus"));
  s.push(lead([[66,206],[190,182]],18,210,"Myometrium","start",hl,"uterus"));
  s.push(lead([[438,188],[242,160]],442,192,"Endometrium","end",hl,"endo"));
  s.push(lead([[438,234],[250,236]],442,238,"Cervix","end",hl,null));
  s.push(lead([[438,276],[258,272]],442,280,"Vagina","end",hl,null));
  s.push("</svg>");
  return s.join("");
};

FIG.journey=function(){
  var JP="M62 128 Q118 72 196 80 Q296 90 352 158";
  var s=[sOpen(470,216,"The egg's journey from the ovary along the tube to the uterus")];
  s.push('<defs><path id="jp" d="'+JP+'"/></defs>');
  s.push('<path d="'+JP+'" fill="none" stroke="var(--madder-soft)" stroke-width="26" stroke-linecap="round"/>');
  s.push('<path d="'+JP+'" fill="none" stroke="var(--surface)" stroke-width="14" stroke-linecap="round"/>');
  s.push('<ellipse cx="180" cy="78" rx="44" ry="17" transform="rotate(-3 180 78)" fill="var(--surface)" stroke="var(--madder-soft)" stroke-width="9"/>');
  s.push('<path d="M330 152 Q382 132 416 170 Q420 202 384 208 Q344 204 330 178 Z" fill="var(--madder-soft)" stroke="var(--madder)"/>');
  s.push('<ellipse cx="46" cy="140" rx="27" ry="19" fill="var(--sunk)" stroke="var(--ink-2)"/>');
  [[-16,-14],[-20,-4],[-16,8],[-6,16]].forEach(function(o){
    s.push('<line x1="64" y1="126" x2="'+(64+o[0])+'" y2="'+(126+o[1])+'" stroke="var(--madder)" stroke-width="2.5" stroke-linecap="round"/>');
  });
  var st="";
  for(var k=0;k<8;k++){ var a=k*Math.PI/4, r=(k%2?5:11); st+=(k?"L":"M")+(180+r*Math.cos(a)).toFixed(1)+" "+(78+r*Math.sin(a)).toFixed(1); }
  s.push('<path d="'+st+'Z" fill="var(--ochre)"/>');
  var dot='<circle r="7" fill="var(--accent)" stroke="var(--surface)" stroke-width="1.5">';
  if(!REDUCE) dot+='<animateMotion dur="9s" repeatCount="indefinite" rotate="auto"><mpath href="#jp"/></animateMotion>';
  dot+='</circle>';
  s.push(REDUCE ? '<circle cx="196" cy="80" r="7" fill="var(--accent)" stroke="var(--surface)" stroke-width="1.5"/>' : dot);
  s.push(lead([[40,176],[44,160]],36,190,"Ovary releases","start"));
  s.push('<text class="flab" x="36" y="204" text-anchor="start">the egg</text>');
  s.push(lead([[86,44],[70,118]],90,40,"Fimbriae sweep it in","start"));
  s.push(lead([[180,34],[180,60]],180,28,"Ampulla — fertilisation happens HERE","middle"));
  s.push(lead([[300,46],[280,84]],304,42,"not in the uterus","start"));
  s.push(lead([[382,120],[378,150]],386,114,"Uterus — arrives after","end"));
  s.push('<text class="flab" x="386" y="100" text-anchor="end">about 5 days</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.follicle=function(hl){
  var s=[sOpen(470,208,"One follicle's life: growth, ovulation, corpus luteum, scar")];
  s.push('<ellipse cx="235" cy="100" rx="222" ry="78" fill="var(--sunk)" stroke="var(--line)"/>');
  var A=!REDUCE;
  function st(i,x,r,inner,fill,cls){
    var g='<g class="'+cls+(A?" fstage":"")+'" style="animation-delay:'+(i*0.75)+'s">';
    g+='<circle cx="'+x+'" cy="100" r="'+r+'" fill="'+fill+'" stroke="var(--line)" stroke-width="1.5"/>';
    if(inner) g+='<circle cx="'+(x+(r>14?r*0.42:0))+'" cy="100" r="'+inner+'" fill="var(--accent)"/>';
    return g+'</g>';
  }
  var eggC=shp(hl,'egg'), clC=shp(hl,'cl');
  s.push(st(0,52,7,3,"var(--surface)",eggC));
  s.push(st(1,112,13,5,"var(--surface)",eggC));
  s.push(st(2,180,20,6,"var(--accent-soft)",eggC));
  s.push(st(3,254,28,7,"var(--accent-soft)",eggC));
  s.push('<g class="'+eggC+(A?" fstage":"")+'" style="animation-delay:3s">');
  s.push('<path d="M320 72 A28 28 0 1 0 320 128" fill="none" stroke="var(--line)" stroke-width="2" stroke-dasharray="5 4"/>');
  s.push('<circle cx="348" cy="70" r="7" fill="var(--accent)"/>');
  s.push('<path d="M330 84 L344 78 M332 92 L348 90 M330 100 L344 104" stroke="var(--ochre)" stroke-width="2" stroke-linecap="round"/></g>');
  s.push('<g class="'+clC+(A?" fstage":"")+'" style="animation-delay:3.75s"><circle cx="392" cy="100" r="21" fill="var(--ochre)" stroke="var(--line)" stroke-width="1.5"/></g>');
  s.push('<g class="'+clC+(A?" fstage":"")+'" style="animation-delay:4.5s"><circle cx="438" cy="100" r="11" fill="var(--line)"/></g>');
  var names=[["Primordial",52],["Primary",112],["Antral",180],["Mature",254],["Ovulation",322],["Corpus luteum",392],["Scar",438]];
  names.forEach(function(n){ s.push('<text class="flab" x="'+n[1]+'" y="196" text-anchor="middle">'+n[0]+'</text>'); });
  [["resting",52],["day 7",180],["day 12",254],["day 14",322],["days 15–26",392],["day 28",438]].forEach(function(n){
    s.push('<text class="flab" x="'+n[1]+'" y="16" text-anchor="middle">'+n[0]+'</text>'); });
  s.push("</svg>");
  return s.join("");
};

FIG.endoLayers=function(){
  var s=[sOpen(470,208,"The uterine lining in cross-section at three points in the cycle")];
  var panels=[
    [30,13,"Day 3","shed — 2.2 mm","m"],
    [180,54,"Day 12","proliferative — 9.1 mm","f"],
    [330,78,"Day 21","secretory — 13.0 mm","l"]];
  panels.forEach(function(p){
    var x=p[0], h=p[1], base=160, w=110;
    s.push('<rect x="'+x+'" y="'+base+'" width="'+w+'" height="26" fill="var(--madder-soft)" stroke="var(--madder)" stroke-width="1"/>');
    var col = p[4]==="m" ? "var(--madder)" : p[4]==="f" ? "var(--accent)" : "var(--indigo)";
    s.push('<rect x="'+x+'" y="'+(base-h)+'" width="'+w+'" height="'+h+'" fill="'+col+'" opacity="0.28" stroke="'+col+'" stroke-width="1.5"/>');
    for(var g=0;g<5;g++){
      var gx=x+16+g*20;
      if(p[4]==="m"){
        s.push('<path d="M'+gx+' '+base+' l0 -'+Math.max(h-4,4)+'" stroke="'+col+'" stroke-width="2" stroke-dasharray="3 3"/>');
      } else if(p[4]==="f"){
        s.push('<path d="M'+gx+' '+base+' l0 -'+(h-6)+'" stroke="'+col+'" stroke-width="2"/>');
      } else {
        var d='M'+gx+' '+base; for(var k=1;k<=6;k++){ d+=' q'+(k%2?7:-7)+' -'+(h/7).toFixed(1)+' 0 -'+(h/6).toFixed(1); }
        s.push('<path d="'+d+'" fill="none" stroke="'+col+'" stroke-width="2"/>');
      }
    }
    if(p[4]==="m"){
      s.push('<path d="M'+(x+w/2)+' '+(base-h-8)+' l0 -22 M'+(x+w/2-6)+' '+(base-h-24)+' l6 -8 l6 8" fill="none" stroke="var(--madder)" stroke-width="2"/>');
      s.push('<text class="flab" x="'+(x+w/2)+'" y="'+(base-h-38)+'" text-anchor="middle">shedding</text>');
    }
    s.push('<text class="flab on" x="'+(x+w/2)+'" y="202" text-anchor="middle">'+p[2]+'</text>');
    s.push('<text class="flab" x="'+(x+w/2)+'" y="'+(base+42)+'" text-anchor="middle">'+p[3]+'</text>');
  });
  s.push('<text class="flab" x="24" y="152" text-anchor="end">lining</text>');
  s.push('<text class="flab" x="24" y="178" text-anchor="end">muscle</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.breast=function(){
  var s=[sOpen(430,248,"Cutaway of the breast showing lobules, ducts and the nipple")];
  s.push('<rect x="336" y="18" width="80" height="214" fill="var(--sunk)"/>');
  s.push('<line x1="336" y1="18" x2="336" y2="232" stroke="var(--ink-2)" stroke-width="2"/>');
  s.push('<path d="M336 30 Q186 42 112 122 Q186 202 336 214 Z" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/>');
  for(var c=0;c<4;c++){
    s.push('<line x1="336" y1="'+(56+c*44)+'" x2="'+(196-c*4)+'" y2="'+(70+c*38)+'" stroke="var(--line)" stroke-width="1" stroke-dasharray="4 4"/>');
  }
  var ducts=[[254,76],[262,100],[266,124],[260,150],[250,174]];
  ducts.forEach(function(d){
    s.push('<path d="M122 122 Q190 '+((122+d[1])/2).toFixed(0)+' '+d[0]+' '+d[1]+'" fill="none" stroke="var(--accent)" stroke-width="3"/>');
    [[0,0],[16,-10],[20,6],[32,-4],[30,12]].forEach(function(o){
      s.push('<circle cx="'+(d[0]+o[0]+8)+'" cy="'+(d[1]+o[1])+'" r="6" fill="var(--accent-soft)" stroke="var(--accent)" stroke-width="1.2"/>');
    });
  });
  s.push('<ellipse cx="110" cy="122" rx="15" ry="19" fill="var(--madder)"/>');
  s.push(lead([[96,86],[106,106]],92,82,"Nipple","end"));
  s.push(lead([[150,196],[180,152]],146,200,"Duct","end"));
  s.push(lead([[300,222],[290,186]],304,226,"Lobule — makes milk","end"));
  s.push(lead([[216,30],[224,62]],220,24,"Cooper's ligament","middle"));
  s.push(lead([[160,56],[178,82]],156,52,"Fat","end"));
  s.push('<text class="flab" x="412" y="240" text-anchor="end">chest wall</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.pelvis=function(){
  var s=[sOpen(470,240,"Two pelvic inlet shapes compared, with the angle below the pubic bone")];
  function inlet(cx,d,label,sub,ang,col){
    var g=[];
    g.push('<path d="'+d+'" fill="var(--sunk)" stroke="'+col+'" stroke-width="3"/>');
    g.push('<path d="M'+cx+' 172 L'+(cx-ang)+' 212 M'+cx+' 172 L'+(cx+ang)+' 212" stroke="'+col+'" stroke-width="3" stroke-linecap="round"/>');
    g.push('<path d="M'+(cx-ang*0.52)+' 199 Q'+cx+' 210 '+(cx+ang*0.52)+' 199" fill="none" stroke="var(--ink-2)" stroke-width="1.2" stroke-dasharray="3 3"/>');
    g.push('<text class="flab on" x="'+cx+'" y="32" text-anchor="middle">'+label+'</text>');
    g.push('<text class="flab" x="'+cx+'" y="232" text-anchor="middle">'+sub+'</text>');
    return g.join("");
  }
  s.push(inlet(126,"M126 44 Q196 54 206 108 Q196 160 126 172 Q56 160 46 108 Q56 54 126 44 Z",
    "Gynecoid","wide angle, over 80° — rounder inlet",46,"var(--accent)"));
  s.push(inlet(344,"M344 44 Q404 70 404 112 Q392 152 344 172 Q296 152 284 112 Q284 70 344 44 Z",
    "Android","narrow angle, under 70° — wedge inlet",26,"var(--ochre)"));
  s.push('<text class="flab" x="235" y="196" text-anchor="middle">seen from above;</text>');
  s.push('<text class="flab" x="235" y="210" text-anchor="middle">angle shown below</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.spark=function(vals,col,peakDay,note){
  var W=320,H=86,x0=10,x1=W-10,y0=16,y1=H-24;
  var s=[sOpen(W,H,"This hormone's level across one cycle")];
  s.push('<line x1="'+x0+'" y1="'+y1+'" x2="'+x1+'" y2="'+y1+'" stroke="var(--line)"/>');
  var d="";
  for(var i=0;i<vals.length;i++){
    var x=x0+(x1-x0)*i/27, y=y1-(y1-y0)*vals[i]/100;
    d+=(i?"L":"M")+x.toFixed(1)+" "+y.toFixed(1);
  }
  s.push('<path d="'+d+'" fill="none" stroke="'+col+'" stroke-width="2.5" stroke-linejoin="round"/>');
  var px=x0+(x1-x0)*(peakDay-1)/27, py=y1-(y1-y0)*vals[peakDay-1]/100;
  s.push('<circle cx="'+px.toFixed(1)+'" cy="'+py.toFixed(1)+'" r="4.5" fill="'+col+'" stroke="var(--surface)" stroke-width="1.5"/>');
  s.push('<text class="flab on" x="'+px.toFixed(1)+'" y="'+(py-9).toFixed(1)+'" text-anchor="middle" fill="'+col+'">'+note+'</text>');
  [1,14,28].forEach(function(dd){
    var x=x0+(x1-x0)*(dd-1)/27;
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(y1+15)+'" text-anchor="middle">day '+dd+'</text>');
  });
  s.push("</svg>");
  return s.join("");
};

/* ---- day-linked figures for the cycle tab ---- */
FIG.ovaryDay=function(d){
  var s=[sOpen(220,180,"What the ovary is doing on this cycle day")];
  s.push('<ellipse cx="110" cy="86" rx="92" ry="60" fill="var(--sunk)" stroke="var(--line)"/>');
  var cap;
  if(d<=4){ s.push('<circle cx="110" cy="86" r="9" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/><circle cx="110" cy="86" r="4" fill="var(--accent)"/>');
    cap="Resting follicles. A new cohort is being recruited."; }
  else if(d<=13){ var r=9+(d-4)*2.1;
    s.push('<circle cx="110" cy="86" r="'+r.toFixed(1)+'" fill="var(--accent-soft)" stroke="var(--accent)" stroke-width="1.5"/>');
    s.push('<circle cx="'+(110+r*0.4).toFixed(1)+'" cy="86" r="6" fill="var(--accent)"/>');
    cap="The dominant follicle is growing. "+Math.round(r*0.8)+" mm and rising."; }
  else if(d<=14){
    s.push('<path d="M108 58 A28 28 0 1 0 108 114" fill="none" stroke="var(--accent)" stroke-width="2" stroke-dasharray="5 4"/>');
    s.push('<circle cx="152" cy="52" r="8" fill="var(--accent)"/>');
    s.push('<path d="M126 68 L142 60 M128 78 L146 74 M126 88 L142 92" stroke="var(--ochre)" stroke-width="2.5" stroke-linecap="round"/>');
    cap="Ovulation. The follicle ruptures and the egg is released."; }
  else if(d<=25){ var rr=23-Math.max(0,d-22)*2.5;
    s.push('<circle cx="110" cy="86" r="'+rr.toFixed(1)+'" fill="var(--ochre)" stroke="var(--line)" stroke-width="1.5"/>');
    cap="Corpus luteum, pumping out progesterone."+(d>22?" Starting to fail.":""); }
  else { s.push('<circle cx="110" cy="86" r="11" fill="var(--line)"/>');
    cap="The corpus luteum has died. Hormones fall, the period starts."; }
  s.push('<text class="flab" x="110" y="166" text-anchor="middle">ovary</text>');
  s.push("</svg>");
  return [s.join(""),cap];
};

FIG.mucusDay=function(d){
  var fertile = d>=10 && d<=15;
  var s=[sOpen(220,180,"Cervical mucus structure on this cycle day")];
  s.push('<rect x="36" y="18" width="148" height="128" rx="8" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/>');
  var col = fertile ? "var(--accent)" : "var(--ink-2)";
  if(fertile){
    for(var i=0;i<7;i++){ var x=48+i*19;
      s.push('<path d="M'+x+' 142 Q'+(x+4)+' 82 '+x+' 22" fill="none" stroke="'+col+'" stroke-width="1.6" opacity="0.65"/>'); }
    [[67,112],[105,96],[143,118]].forEach(function(p,i){
      s.push('<g'+(REDUCE?"":' class="swim" style="animation-delay:'+(i*0.9)+'s"')+'><circle cx="'+p[0]+'" cy="'+p[1]+'" r="4.5" fill="var(--madder)"/>'+
        '<path d="M'+p[0]+' '+(p[1]+5)+' q4 7 -1 13" fill="none" stroke="var(--madder)" stroke-width="1.5"/></g>');
    });
  } else {
    for(var j=0;j<8;j++){
      s.push('<line x1="36" y1="'+(26+j*16)+'" x2="184" y2="'+(26+j*16)+'" stroke="'+col+'" stroke-width="1.4" opacity="0.5"/>');
      s.push('<line x1="'+(42+j*18)+'" y1="18" x2="'+(42+j*18)+'" y2="146" stroke="'+col+'" stroke-width="1.4" opacity="0.5"/>');
    }
    [[70,136],[108,138],[146,135]].forEach(function(p){
      s.push('<circle cx="'+p[0]+'" cy="'+p[1]+'" r="4.5" fill="var(--madder)" opacity="0.8"/>');
    });
    s.push('<text class="flab" x="110" y="162" text-anchor="middle">sperm cannot get through</text>');
  }
  if(fertile) s.push('<text class="flab on" x="110" y="162" text-anchor="middle">open channels — sperm pass</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.endoDay=function(d,mm){
  var s=[sOpen(220,180,"The uterine lining in cross-section on this cycle day")];
  var base=142, h=mm*6.6, w=148, x=36;
  s.push('<rect x="'+x+'" y="'+base+'" width="'+w+'" height="22" fill="var(--madder-soft)" stroke="var(--madder)" stroke-width="1"/>');
  var col = d<=5?"var(--madder)" : d<=13?"var(--accent)" : d<=15?"var(--ochre)" : "var(--indigo)";
  s.push('<rect x="'+x+'" y="'+(base-h).toFixed(1)+'" width="'+w+'" height="'+h.toFixed(1)+'" fill="'+col+'" opacity="0.3" stroke="'+col+'" stroke-width="1.5"/>');
  for(var g=0;g<6;g++){
    var gx=x+16+g*23;
    if(d<=5) s.push('<path d="M'+gx+' '+base+' l0 -'+Math.max(h-3,3).toFixed(1)+'" stroke="'+col+'" stroke-width="2" stroke-dasharray="3 3"/>');
    else if(d<=15) s.push('<path d="M'+gx+' '+base+' l0 -'+(h-5).toFixed(1)+'" stroke="'+col+'" stroke-width="2"/>');
    else { var dd='M'+gx+' '+base; for(var k=1;k<=5;k++){ dd+=' q'+(k%2?6:-6)+' -'+(h/6).toFixed(1)+' 0 -'+(h/5).toFixed(1); } s.push('<path d="'+dd+'" fill="none" stroke="'+col+'" stroke-width="2"/>'); }
  }
  if(d<=5) s.push('<path d="M110 '+(base-h-6).toFixed(1)+' l0 -20 M104 '+(base-h-22).toFixed(1)+' l6 -8 l6 8" fill="none" stroke="var(--madder)" stroke-width="2"/>');
  s.push('<text class="flab on" x="110" y="'+(base-h-30).toFixed(1)+'" text-anchor="middle">'+mm.toFixed(1)+' mm</text>');
  s.push('<text class="flab" x="110" y="'+(base+36)+'" text-anchor="middle">muscle wall below</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- lifetime estrogen ---- */
FIG.lifetime=function(){
  var W=660,H=220,L=40,R=16,T=24,B=48;
  var x0=L,x1=W-R,y0=T,y1=H-B;
  function X(age){ return x0+(x1-x0)*age/70; }
  function lvl(age){
    if(age<9) return 4;
    if(age<13) return 4+(age-9)*16;
    if(age<45) return 68;
    if(age<51) return 68-(age-45)*9;
    return 8;
  }
  var s=[sOpen(W,H,"Estrogen across a lifetime, from childhood through menopause")];
  s.push('<line x1="'+x0+'" y1="'+y1+'" x2="'+x1+'" y2="'+y1+'" stroke="var(--line)"/>');
  var up="",lo="";
  for(var a=0;a<=70;a+=0.5){
    var base=lvl(a), amp = a<13?0 : a<45?16 : a<51?26 : 0;
    var wav=Math.sin(a*7.5)*amp;
    var u=base+Math.abs(wav)*0.5+ (amp?8:0), l=base-Math.abs(wav)*0.5-(amp?8:0);
    up+=(a?"L":"M")+X(a).toFixed(1)+" "+(y1-(y1-y0)*Math.max(u,0)/100).toFixed(1);
    lo=(a?"L":"M")+X(a).toFixed(1)+" "+(y1-(y1-y0)*Math.max(l,0)/100).toFixed(1)+(a?lo:"");
  }
  var loPts=[];
  for(var b=70;b>=0;b-=0.5){
    var base2=lvl(b), amp2 = b<13?0 : b<45?16 : b<51?26 : 0;
    var l2=base2-Math.abs(Math.sin(b*7.5)*amp2)*0.5-(amp2?8:0);
    loPts.push("L"+X(b).toFixed(1)+" "+(y1-(y1-y0)*Math.max(l2,0)/100).toFixed(1));
  }
  s.push('<path d="'+up+loPts.join("")+'Z" fill="var(--accent)" opacity="0.22"/>');
  s.push('<path d="'+up+'" fill="none" stroke="var(--accent)" stroke-width="2"/>');
  [[12.5,"Menarche"],[25,"Peak fertility"],[45,"Perimenopause"],[51,"Menopause"]].forEach(function(m){
    var x=X(m[0]);
    s.push('<line x1="'+x.toFixed(1)+'" y1="'+y0+'" x2="'+x.toFixed(1)+'" y2="'+y1+'" stroke="var(--ink-2)" stroke-width="1" stroke-dasharray="4 4" opacity="0.7"/>');
    s.push('<text class="flab on" x="'+x.toFixed(1)+'" y="'+(y0-8)+'" text-anchor="middle">'+m[1]+'</text>');
  });
  [0,10,20,30,40,50,60,70].forEach(function(a){
    s.push('<text class="flab" x="'+X(a).toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+a+'</text>');
  });
  s.push('<text class="flab" x="'+x0+'" y="'+(H-8)+'" text-anchor="start">age in years</text>');
  s.push('<text class="flab" x="'+(x1)+'" y="'+(H-8)+'" text-anchor="end">band width = the monthly swing</text>');
  s.push('<text class="flab" x="6" y="'+(y0+4)+'">estrogen</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- hormone mechanism drawings ---- */
FIG.gnrh=function(){
  var s=[sOpen(470,210,"Slow GnRH pulses favour FSH, fast pulses favour LH")];
  function train(y,n,label,out,col,dur){
    var g=['<line x1="40" y1="'+y+'" x2="300" y2="'+y+'" stroke="var(--line)" stroke-width="1.5"/>'];
    for(var i=0;i<n;i++){
      var x=52+i*(236/n);
      g.push('<g'+(REDUCE?"":' class="pulse" style="animation-delay:'+(i*dur/n).toFixed(2)+'s;animation-duration:'+dur+'s"')+'>'+
        '<path d="M'+x+' '+y+' l7 -34 l7 34" fill="none" stroke="'+col+'" stroke-width="2.5" stroke-linejoin="round"/></g>');
    }
    g.push('<text class="flab on" x="36" y="'+(y-18)+'" text-anchor="end">'+label+'</text>');
    g.push('<path d="M306 '+(y-12)+' l22 0 l-6 -5 m6 5 l-6 5" fill="none" stroke="var(--ink-2)" stroke-width="1.5"/>');
    g.push('<text class="flab on" x="336" y="'+(y-8)+'" text-anchor="start" fill="'+col+'">'+out+'</text>');
    return g.join("");
  }
  s.push(train(70,4,"SLOW pulses","more FSH","var(--ochre)",4));
  s.push(train(160,10,"FAST pulses","more LH","var(--madder)",2));
  s.push('<text class="flab" x="235" y="196" text-anchor="middle">Same hormone, same amount. Only the rate changes — and that changes the answer.</text>');
  s.push('<text class="flab" x="235" y="22" text-anchor="middle">GnRH from the hypothalamus</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.fshThreshold=function(){
  var s=[sOpen(470,200,"Follicles that fall below the dropping FSH threshold break down")];
  s.push('<path d="M40 60 Q200 76 430 132" fill="none" stroke="var(--ochre)" stroke-width="2.5" stroke-dasharray="7 5"/>');
  s.push('<text class="flab on" x="40" y="32" text-anchor="start" fill="var(--ochre)">FSH available — falls through the week</text>');
  var f=[[80,96,13],[140,112,11],[200,86,15],[262,128,10],[324,140,9],[386,78,19]];
  f.forEach(function(p,i){
    var survives = i===5;
    s.push('<circle cx="'+p[0]+'" cy="'+p[1]+'" r="'+p[2]+'" fill="'+(survives?"var(--accent-soft)":"var(--sunk)")+'" stroke="'+(survives?"var(--accent)":"var(--line)")+'" stroke-width="'+(survives?2.5:1.5)+'"'+(survives?"":' opacity="0.55"')+'/>');
    if(!survives) s.push('<path d="M'+(p[0]-6)+' '+(p[1]+p[2]+10)+' l12 12 M'+(p[0]+6)+' '+(p[1]+p[2]+10)+' l-12 12" stroke="var(--ink-2)" stroke-width="1.6" opacity="0.6"/>');
  });
  s.push(lead([[430,44],[398,58]],460,40,"needs least FSH → survives","end"));
  s.push('<text class="flab" x="200" y="186" text-anchor="middle">the rest break down (atresia)</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.lhSurge=function(){
  var s=[sOpen(470,206,"The LH surge, then ovulation about 36 hours later")];
  s.push('<line x1="36" y1="130" x2="300" y2="130" stroke="var(--line)" stroke-width="1.5"/>');
  s.push('<path d="M36 126 L120 124 L150 36 L176 120 L300 126" fill="none" stroke="var(--madder)" stroke-width="2.5" stroke-linejoin="round"/>');
  s.push('<text class="flab on" x="150" y="28" text-anchor="middle" fill="var(--madder)">LH surge</text>');
  s.push('<path d="M176 76 L300 76" stroke="var(--ink-2)" stroke-width="1.5" stroke-dasharray="5 4"/>');
  s.push('<path d="M300 76 l-7 -5 m7 5 l-7 5" fill="none" stroke="var(--ink-2)" stroke-width="1.5"/>');
  s.push('<text class="flab on" x="238" y="68" text-anchor="middle">about 36 hours</text>');
  s.push('<path d="M334 100 A26 26 0 1 0 334 152" fill="none" stroke="var(--accent)" stroke-width="2" stroke-dasharray="5 4"/>');
  s.push('<circle cx="362" cy="96" r="8" fill="var(--accent)"/>');
  s.push('<path d="M344 112 L358 106 M346 122 L362 120" stroke="var(--ochre)" stroke-width="2.5" stroke-linecap="round"/>');
  s.push('<text class="flab on" x="360" y="166" text-anchor="middle" fill="var(--accent)">ovulation</text>');
  s.push('<text class="flab" x="36" y="196" text-anchor="start">This surge is what a urine ovulation test detects.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.feedback=function(){
  var s=[sOpen(470,210,"Estradiol suppresses LH at normal levels but triggers it when very high")];
  function loop(x,sign,col,top,bot,note){
    var g=[];
    g.push('<rect x="'+x+'" y="34" width="180" height="42" rx="8" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/>');
    g.push('<text class="bxt" x="'+(x+90)+'" y="60" text-anchor="middle">'+top+'</text>');
    g.push('<rect x="'+x+'" y="132" width="180" height="42" rx="8" fill="var(--surface)" stroke="'+col+'" stroke-width="2"/>');
    g.push('<text class="bxt" x="'+(x+90)+'" y="158" text-anchor="middle" fill="'+col+'">'+bot+'</text>');
    g.push('<path d="M'+(x+90)+' 78 L'+(x+90)+' 128" stroke="'+col+'" stroke-width="2.5"/>');
    g.push('<path d="M'+(x+90)+' 130 l-6 -8 m6 8 l6 -8" fill="none" stroke="'+col+'" stroke-width="2.5"/>');
    g.push('<circle cx="'+(x+90)+'" cy="103" r="14" fill="'+col+'"/>');
    g.push('<text class="sign" x="'+(x+90)+'" y="110" text-anchor="middle">'+sign+'</text>');
    g.push('<text class="flab" x="'+(x+90)+'" y="196" text-anchor="middle">'+note+'</text>');
    return g.join("");
  }
  s.push(loop(24,"−","var(--ink-2)","Estradiol at normal levels","LH held DOWN","most of the cycle"));
  s.push(loop(262,"+","var(--madder)","Estradiol very high for 48 h","LH SURGES","once, around day 13"));
  s.push('<text class="flab on" x="235" y="22" text-anchor="middle">Same hormone. Same receiver. Opposite answer.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.p4Targets=function(){
  var s=[sOpen(470,220,"The four things progesterone does after ovulation")];
  s.push('<circle cx="100" cy="110" r="52" fill="var(--indigo)" opacity="0.18" stroke="var(--indigo)" stroke-width="2"/>');
  s.push('<text class="bxt" x="100" y="106" text-anchor="middle">Progesterone</text>');
  s.push('<text class="flab" x="100" y="124" text-anchor="middle">from the corpus luteum</text>');
  var t=[["Uterine lining","turns secretory — ready to implant",26],
         ["Cervix","mucus thickens into a plug",86],
         ["Thermostat","waking temperature +0.3 °C",146],
         ["Brain","allopregnanolone acts on GABA",200]];
  t.forEach(function(p,i){
    var y=p[2]+14;
    s.push('<path d="M156 110 Q210 110 236 '+y+'" fill="none" stroke="var(--indigo)" stroke-width="2"/>');
    s.push('<path d="M236 '+y+' l-9 -3 m9 3 l-7 6" fill="none" stroke="var(--indigo)" stroke-width="2"/>');
    s.push('<text class="flab on" x="244" y="'+(y-3)+'" text-anchor="start" fill="var(--indigo)">'+p[0]+'</text>');
    s.push('<text class="flab" x="244" y="'+(y+11)+'" text-anchor="start">'+p[1]+'</text>');
  });
  s.push("</svg>");
  return s.join("");
};

FIG.hcgAmh=function(){
  var s=[sOpen(470,200,"hCG doubles every two days in early pregnancy")];
  var x0=44,x1=300,y0=30,y1=150, d="";
  for(var i=0;i<=14;i++){
    var x=x0+(x1-x0)*i/14, v=Math.min(Math.pow(2,i/2)/128,1);
    d+=(i?"L":"M")+x.toFixed(1)+" "+(y1-(y1-y0)*v).toFixed(1);
  }
  s.push('<line x1="'+x0+'" y1="'+y1+'" x2="'+x1+'" y2="'+y1+'" stroke="var(--line)"/>');
  s.push('<line x1="'+x0+'" y1="126" x2="'+x1+'" y2="126" stroke="var(--accent)" stroke-width="1.5" stroke-dasharray="5 4"/>');
  s.push('<text class="flab on" x="'+x0+'" y="120" text-anchor="start" fill="var(--accent)">a test turns positive here</text>');
  s.push('<path d="'+d+'" fill="none" stroke="var(--madder)" stroke-width="2.5"/>');
  s.push('<text class="flab on" x="306" y="40" text-anchor="start" fill="var(--madder)">hCG</text>');
  s.push('<text class="flab" x="306" y="54" text-anchor="start">only ever present</text>');
  s.push('<text class="flab" x="306" y="68" text-anchor="start">in pregnancy</text>');
  s.push('<text class="flab" x="'+x0+'" y="'+(y1+16)+'" text-anchor="start">implantation</text>');
  s.push('<text class="flab" x="'+x1+'" y="'+(y1+16)+'" text-anchor="end">+2 weeks</text>');
  s.push('<text class="flab" x="44" y="186" text-anchor="start">AMH works the other way: it counts follicles left, and only falls with age.</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- myth-busting and scale ---- */
FIG.hymenMyth=function(){
  var s=[sOpen(470,210,"The hymen is a crescent rim, not a sealed membrane")];
  s.push('<circle cx="110" cy="100" r="54" fill="var(--sunk)" stroke="var(--ink-2)" stroke-width="2"/>');
  s.push('<path d="M76 66 l68 68 M144 66 l-68 68" stroke="var(--madder)" stroke-width="4" stroke-linecap="round"/>');
  s.push('<text class="flab on" x="110" y="180" text-anchor="middle" fill="var(--madder)">THE MYTH</text>');
  s.push('<text class="flab" x="110" y="194" text-anchor="middle">a sealed membrane that "breaks"</text>');
  var v=[[280,"crescent"],[370,"ring"],[440,"fringed"]];
  v.forEach(function(p,i){
    var cx=p[0];
    s.push('<circle cx="'+cx+'" cy="100" r="34" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/>');
    if(i===0) s.push('<path d="M'+(cx-26)+' 106 A30 30 0 0 0 '+(cx+26)+' 106" fill="none" stroke="var(--madder)" stroke-width="7" stroke-linecap="round"/>');
    if(i===1) s.push('<circle cx="'+cx+'" cy="100" r="27" fill="none" stroke="var(--madder)" stroke-width="6"/>');
    if(i===2){ for(var k=0;k<9;k++){ var a=k*Math.PI*2/9;
      s.push('<line x1="'+(cx+30*Math.cos(a)).toFixed(1)+'" y1="'+(100+30*Math.sin(a)).toFixed(1)+'" x2="'+(cx+19*Math.cos(a)).toFixed(1)+'" y2="'+(100+19*Math.sin(a)).toFixed(1)+'" stroke="var(--madder)" stroke-width="5" stroke-linecap="round"/>'); } }
    s.push('<text class="flab" x="'+cx+'" y="152" text-anchor="middle">'+p[1]+'</text>');
  });
  s.push('<text class="flab on" x="358" y="180" text-anchor="middle" fill="var(--accent)">THE REALITY</text>');
  s.push('<text class="flab" x="358" y="194" text-anchor="middle">a thin rim with a wide opening — all normal</text>');
  s.push('<text class="flab" x="196" y="100" text-anchor="middle">vs</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.eggScale=function(){
  var s=[sOpen(470,180,"The egg next to sperm, drawn to true relative scale")];
  s.push('<circle cx="110" cy="88" r="58" fill="var(--accent-soft)" stroke="var(--accent)" stroke-width="2"/>');
  s.push('<circle cx="110" cy="88" r="42" fill="var(--accent)" opacity="0.25"/>');
  s.push('<text class="flab on" x="110" y="166" text-anchor="middle" fill="var(--accent)">Egg — 0.1 mm across</text>');
  for(var i=0;i<24;i++){
    var x=240+(i%8)*28, y=44+Math.floor(i/8)*36;
    s.push('<g><ellipse cx="'+x+'" cy="'+y+'" rx="3.4" ry="2.6" fill="var(--madder)"/>'+
      '<path d="M'+(x+3)+' '+y+' q8 4 14 -2" fill="none" stroke="var(--madder)" stroke-width="1.3"/></g>');
  }
  s.push('<text class="flab on" x="330" y="166" text-anchor="middle" fill="var(--madder)">Sperm — about 1/20th the width</text>');
  s.push('<text class="flab" x="110" y="22" text-anchor="middle">the largest cell in the body — just visible unaided</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- fertility: the spread of real ovulation days ---- */
FIG.spread=function(){
  var W=660,H=270,L=40,R=16,T=34,B=42;
  var x0=L,x1=W-R,y0=T,y1=H-B, maxD=42;
  function X(d){ return x0+(x1-x0)*(d-1)/(maxD-1); }
  var ov=[14,12,15,13,16,11,14,18,10,13,15,9,14,17,12,20,13,8,16,26];
  var s=[sOpen(W,H,"Twenty women's fertile windows, placed where they actually fell")];
  [1,7,14,21,28,35,42].forEach(function(d){
    s.push('<line x1="'+X(d).toFixed(1)+'" y1="'+y0+'" x2="'+X(d).toFixed(1)+'" y2="'+y1+'" stroke="var(--line)" stroke-width="1"/>');
    s.push('<text class="flab" x="'+X(d).toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+d+'</text>');
  });
  s.push('<rect x="'+X(10).toFixed(1)+'" y="'+y0+'" width="'+(X(17)-X(10)).toFixed(1)+'" height="'+(y1-y0)+'" fill="var(--ochre)" opacity="0.12"/>');
  s.push('<text class="flab on" x="'+((X(10)+X(17))/2).toFixed(1)+'" y="'+(y0-16)+'" text-anchor="middle" fill="var(--ochre)">what the guidelines used to say: days 10–17</text>');
  var rowH=(y1-y0-6)/ov.length;
  ov.forEach(function(d,i){
    var y=y0+4+i*rowH;
    var inside = (d-5)>=10 && d<=17;
    s.push('<rect x="'+X(d-5).toFixed(1)+'" y="'+y.toFixed(1)+'" width="'+(X(d)-X(d-5)).toFixed(1)+'" height="'+(rowH-2.4).toFixed(1)+'" rx="2" fill="'+(inside?"var(--accent)":"var(--madder)")+'"/>');
  });
  s.push('<text class="flab" x="'+x0+'" y="'+(H-8)+'" text-anchor="start">cycle day</text>');
  s.push('<text class="flab" x="'+x1+'" y="'+(H-8)+'" text-anchor="end">each bar = one woman’s six fertile days</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.bbt=function(day){
  var W=470,H=170,L=46,R=14,T=18,B=34;
  var x0=L,x1=W-R,y0=T,y1=H-B, lo=36.15, hi=36.85;
  var s=[sOpen(W,H,"Waking temperature across the cycle, with the step after ovulation")];
  [36.2,36.4,36.6,36.8].forEach(function(v){
    var y=y1-(y1-y0)*(v-lo)/(hi-lo);
    s.push('<line x1="'+x0+'" y1="'+y.toFixed(1)+'" x2="'+x1+'" y2="'+y.toFixed(1)+'" stroke="var(--line)"/>');
    s.push('<text class="flab" x="'+(x0-6)+'" y="'+(y+3).toFixed(1)+'" text-anchor="end">'+v.toFixed(1)+'</text>');
  });
  var d="";
  for(var i=0;i<28;i++){
    var x=x0+(x1-x0)*i/27, y=y1-(y1-y0)*(BBT[i]-lo)/(hi-lo);
    d+=(i?"L":"M")+x.toFixed(1)+" "+y.toFixed(1);
    s.push('<circle cx="'+x.toFixed(1)+'" cy="'+y.toFixed(1)+'" r="'+((i+1)===day?4.5:2.4)+'" fill="'+((i+1)===day?"var(--ink)":"var(--ochre)")+'"/>');
  }
  s.push('<path d="'+d+'" fill="none" stroke="var(--ochre)" stroke-width="2"/>');
  var xo=x0+(x1-x0)*13.5/27;
  s.push('<line x1="'+xo.toFixed(1)+'" y1="'+y0+'" x2="'+xo.toFixed(1)+'" y2="'+y1+'" stroke="var(--accent)" stroke-width="1.5" stroke-dasharray="4 4"/>');
  s.push('<text class="flab on" x="'+(xo+6).toFixed(1)+'" y="'+(y0+10)+'" text-anchor="start" fill="var(--accent)">ovulation — the step comes AFTER</text>');
  [1,7,14,21,28].forEach(function(dd){
    var x=x0+(x1-x0)*(dd-1)/27;
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+dd+'</text>');
  });
  s.push('<text class="flab" x="'+(x0-6)+'" y="'+(y0+4)+'" text-anchor="end">°C</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.overlap=function(){
  var W=660,H=210,L=30,R=16,T=30,B=48;
  var x0=L,x1=W-R,y0=T,y1=H-B;
  function curve(mu,sd,amp){
    var d="";
    for(var i=0;i<=120;i++){
      var v=42+(i/120)*18;
      var y=amp*Math.exp(-Math.pow(v-mu,2)/(2*sd*sd));
      var x=x0+(x1-x0)*i/120;
      d+=(i?"L":"M")+x.toFixed(1)+" "+(y1-(y1-y0)*y).toFixed(1);
    }
    return d;
  }
  var s=[sOpen(W,H,"Two populations' menopause ages overlap almost completely")];
  s.push('<line x1="'+x0+'" y1="'+y1+'" x2="'+x1+'" y2="'+y1+'" stroke="var(--line)"/>');
  s.push('<path d="'+curve(51.3,2.5,1)+'L'+x1+' '+y1+' L'+x0+' '+y1+'Z" fill="var(--accent)" opacity="0.2"/>');
  s.push('<path d="'+curve(52.1,2.5,1)+'L'+x1+' '+y1+' L'+x0+' '+y1+'Z" fill="var(--madder)" opacity="0.2"/>');
  s.push('<path d="'+curve(51.3,2.5,1)+'" fill="none" stroke="var(--accent)" stroke-width="2"/>');
  s.push('<path d="'+curve(52.1,2.5,1)+'" fill="none" stroke="var(--madder)" stroke-width="2"/>');
  [[51.3,"Black 51.3"],[51.5,"White 51.5"],[51.6,"Chinese 51.6"],[52.1,"Japanese 52.1"]].forEach(function(m,i){
    var x=x0+(x1-x0)*(m[0]-42)/18;
    s.push('<line x1="'+x.toFixed(1)+'" y1="'+(y1-8)+'" x2="'+x.toFixed(1)+'" y2="'+(y1+8)+'" stroke="var(--ink)" stroke-width="2"/>');
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(y1+22+(i%2)*14)+'" text-anchor="middle">'+m[1]+'</text>');
  });
  [44,48,52,56,60].forEach(function(a){
    var x=x0+(x1-x0)*(a-42)/18;
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(H-8)+'" text-anchor="middle">'+a+'</text>');
  });
  s.push('<text class="flab on" x="'+((x0+x1)/2)+'" y="'+(y0-10)+'" text-anchor="middle">All four group means sit inside this shared bulk.</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- sex drive ---- */
FIG.desireModel=function(){
  var s=[sOpen(470,250,"Two normal patterns of desire: one that starts first and one that follows arousal")];
  s.push('<text class="flab on" x="105" y="22" text-anchor="middle">SPONTANEOUS</text>');
  s.push('<text class="flab" x="105" y="36" text-anchor="middle">desire comes first</text>');
  ["Desire","Arousal","Sex"].forEach(function(t,i){
    var y=58+i*58;
    s.push('<rect x="22" y="'+y+'" width="166" height="36" rx="7" fill="var(--surface)" stroke="var(--line)" stroke-width="1.5"/>');
    s.push('<text class="bxt" x="105" y="'+(y+23)+'" text-anchor="middle">'+t+'</text>');
    if(i<2) s.push('<path d="M105 '+(y+38)+' l0 16 m-6 -6 l6 6 l6 -6" fill="none" stroke="var(--ink-2)" stroke-width="2"/>');
  });
  s.push('<line x1="222" y1="40" x2="222" y2="212" stroke="var(--line)" stroke-width="1.5" stroke-dasharray="5 4"/>');
  s.push('<text class="flab on" x="352" y="22" text-anchor="middle">RESPONSIVE</text>');
  s.push('<text class="flab" x="352" y="36" text-anchor="middle">desire comes second</text>');
  var bx=[[250,58,"Willing to","start"],[366,58,"Arousal","begins"],[366,146,"Desire","appears"],[250,146,"It feels","good"]];
  bx.forEach(function(b){
    s.push('<rect x="'+b[0]+'" y="'+b[1]+'" width="92" height="44" rx="7" fill="var(--accent-soft)" stroke="var(--accent)" stroke-width="1.5"/>');
    s.push('<text class="flab on" x="'+(b[0]+46)+'" y="'+(b[1]+20)+'" text-anchor="middle">'+b[2]+'</text>');
    s.push('<text class="flab on" x="'+(b[0]+46)+'" y="'+(b[1]+34)+'" text-anchor="middle">'+b[3]+'</text>');
  });
  function arw(d){ return '<path d="'+d+'" fill="none" stroke="var(--accent)" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>'; }
  s.push(arw("M344 80 L360 80 M354 75 L360 80 L354 85"));
  s.push(arw("M412 104 L412 140 M407 134 L412 140 L417 134"));
  s.push(arw("M364 168 L348 168 M354 163 L348 168 L354 173"));
  s.push(arw("M296 142 L296 106 M291 112 L296 106 L301 112"));
  s.push('<text class="flab" x="235" y="240" text-anchor="middle">Both are normal. Many people mostly run the second pattern.</text>');
  s.push("</svg>");
  return s.join("");
};

var DESIRE=[30,28,30,34,38,44,50,56,63,71,79,88,95,100,84,70,60,54,50,48,46,44,42,40,38,34,32,30];
FIG.desireCycle=function(){
  var W=660,H=226,L=38,R=16,T=30,B=42;
  var x0=L,x1=W-R,y0=T,y1=H-B;
  function X(d){ return x0+(x1-x0)*(d-1)/27; }
  var s=[sOpen(W,H,"Sexual desire across one cycle, next to estradiol and progesterone")];
  s.push('<rect x="'+X(9).toFixed(1)+'" y="'+y0+'" width="'+(X(14)-X(9)).toFixed(1)+'" height="'+(y1-y0)+'" fill="var(--ochre)" opacity="0.14"/>');
  s.push('<text class="flab on" x="'+((X(9)+X(14))/2).toFixed(1)+'" y="'+(y0-10)+'" text-anchor="middle" fill="var(--ochre)">fertile window</text>');
  s.push('<line x1="'+x0+'" y1="'+y1+'" x2="'+x1+'" y2="'+y1+'" stroke="var(--line)"/>');
  function line(vals,col,w,op){
    var d="";
    for(var i=0;i<28;i++){ d+=(i?"L":"M")+X(i+1).toFixed(1)+" "+(y1-(y1-y0)*vals[i]/100).toFixed(1); }
    return '<path d="'+d+'" fill="none" stroke="'+col+'" stroke-width="'+w+'" opacity="'+op+'" stroke-linejoin="round"/>';
  }
  s.push(line(E2,"var(--accent)",2,"0.4"));
  s.push(line(P4,"var(--indigo)",2,"0.4"));
  s.push(line(DESIRE,"var(--madder)",3,"1"));
  s.push('<text class="flab on" x="'+X(17).toFixed(1)+'" y="'+(y1-(y1-y0)*0.68).toFixed(1)+'" text-anchor="start" fill="var(--madder)">desire</text>');
  s.push('<text class="flab" x="'+X(4).toFixed(1)+'" y="'+(y1-(y1-y0)*0.30).toFixed(1)+'" text-anchor="start" fill="var(--accent)">estradiol</text>');
  s.push('<text class="flab" x="'+X(23).toFixed(1)+'" y="'+(y1-(y1-y0)*0.86).toFixed(1)+'" text-anchor="start" fill="var(--indigo)">progesterone</text>');
  [1,7,14,21,28].forEach(function(d){
    s.push('<text class="flab" x="'+X(d).toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+d+'</text>'); });
  s.push('<text class="flab" x="'+x0+'" y="'+(H-8)+'" text-anchor="start">cycle day</text>');
  s.push('<text class="flab" x="'+x1+'" y="'+(H-8)+'" text-anchor="end">average pattern — individuals vary a lot</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.desirePredictors=function(){
  var W=470,H=200,L=152,R=56,T=26,B=38;
  var x0=L,x1=W-R,y0=T,y1=H-B;
  var rows=[["Is it the weekend?",0.38,"var(--ochre)"],["Progesterone (down)",0.20,"var(--indigo)"],
            ["Estradiol (up)",0.16,"var(--accent)"],["Testosterone",0.0,"var(--ink-2)"]];
  var s=[sOpen(W,H,"How strongly each thing predicted day-to-day desire")];
  var h=(y1-y0)/rows.length;
  rows.forEach(function(r,i){
    var y=y0+i*h+3, bw=(x1-x0)*r[1]/0.45;
    s.push('<rect x="'+x0+'" y="'+y.toFixed(1)+'" width="'+Math.max(bw,2).toFixed(1)+'" height="'+(h-10).toFixed(1)+'" rx="3" fill="'+r[2]+'"/>');
    s.push('<text class="flab" x="'+(x0-8)+'" y="'+(y+h/2-2).toFixed(1)+'" text-anchor="end">'+r[0]+'</text>');
    s.push('<text class="flab on" x="'+(x0+Math.max(bw,2)+7).toFixed(1)+'" y="'+(y+h/2-2).toFixed(1)+'" text-anchor="start" fill="'+r[2]+'">'+(r[1]?r[1].toFixed(2):"no effect")+'</text>');
  });
  s.push('<text class="flab" x="'+x0+'" y="'+(y0-10)+'" text-anchor="start">bigger bar = stronger predictor of desire that day</text>');
  s.push('<text class="flab" x="'+x0+'" y="'+(H-8)+'" text-anchor="start">43 women, tracked daily, hormones measured in saliva</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.desireDistress=function(){
  var W=470,H=210;
  var s=[sOpen(W,H,"Out of 100 women, how many report low desire and how many are distressed by it")];
  for(var i=0;i<100;i++){
    var col=Math.floor(i/10), row=i%10;
    var x=120+col*26, y=24+row*15;
    var fill = i<10 ? "var(--madder)" : i<39 ? "var(--accent)" : "var(--line)";
    s.push('<circle cx="'+x+'" cy="'+y+'" r="5.4" fill="'+fill+'"/>');
  }
  s.push('<text class="flab on" x="108" y="34" text-anchor="end" fill="var(--madder)">10 — low desire</text>');
  s.push('<text class="flab on" x="108" y="48" text-anchor="end" fill="var(--madder)">AND distressed by it</text>');
  s.push('<text class="flab" x="108" y="62" text-anchor="end">(this is what gets</text>');
  s.push('<text class="flab" x="108" y="76" text-anchor="end">diagnosed as HSDD)</text>');
  s.push('<text class="flab on" x="108" y="112" text-anchor="end" fill="var(--accent)">29 more — low desire,</text>');
  s.push('<text class="flab on" x="108" y="126" text-anchor="end" fill="var(--accent)">not bothered by it</text>');
  s.push('<text class="flab" x="108" y="162" text-anchor="end">61 — no low desire</text>');
  s.push('<text class="flab" x="20" y="200" text-anchor="start">From 31,581 US women. Distress is the dividing line, not the number.</text>');
  s.push("</svg>");
  return s.join("");
};

/* ---- oral contraception ---- */
FIG.pillWork=function(){
  var s=[sOpen(660,230,"The three ways a combined pill prevents pregnancy")];
  var cols=[[110,"1","Stops ovulation","Steady hormones switch off the FSH and LH surge. No egg is released.","var(--accent)"],
            [330,"2","Thickens cervical mucus","The mucus stays in its locked, non-fertile state all month. Sperm cannot pass.","var(--madder)"],
            [550,"3","Thins the uterine lining","A thinner lining is less receptive. This is also why periods get lighter.","var(--indigo)"]];
  cols.forEach(function(c){
    var x=c[0];
    s.push('<circle cx="'+x+'" cy="54" r="30" fill="'+c[4]+'" opacity="0.16" stroke="'+c[4]+'" stroke-width="2"/>');
    s.push('<text x="'+x+'" y="63" text-anchor="middle" fill="'+c[4]+'" style="font-family:Newsreader,Georgia,serif;font-size:26px;font-weight:600">'+c[1]+'</text>');
    s.push('<text class="flab on" x="'+x+'" y="110" text-anchor="middle" fill="'+c[4]+'">'+c[2]+'</text>');
    var words=c[3].split(" "), line="", y=130;
    words.forEach(function(w){
      if((line+" "+w).length>26){ s.push('<text class="flab" x="'+x+'" y="'+y+'" text-anchor="middle">'+line+'</text>'); line=w; y+=15; }
      else line = line ? line+" "+w : w;
    });
    s.push('<text class="flab" x="'+x+'" y="'+y+'" text-anchor="middle">'+line+'</text>');
  });
  s.push('<text class="flab" x="330" y="214" text-anchor="middle">A progestogen-only pill relies mainly on 2 and 3. Desogestrel ones also stop ovulation.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.cancerBalance=function(){
  var W=660,H=238,L=172,R=170,T=34,B=36;
  var cx=(L+(W-R))/2, half=(W-R-L)/2;
  var y0=T,y1=H-B;
  var rows=[["Ovarian cancer",-40,"protection lasts 30 years"],
            ["Endometrial cancer",-24,"per 5 years; lasts 30+ years"],
            ["Colorectal cancer",-18,"evidence less consistent"],
            ["Breast cancer",23,"gone ~10 years after stopping"]];
  var s=[sOpen(W,H,"Cancers the pill makes less likely and more likely, with how long each effect lasts")];
  s.push('<line x1="'+cx+'" y1="'+(y0-8)+'" x2="'+cx+'" y2="'+y1+'" stroke="var(--ink-2)" stroke-width="1.5"/>');
  s.push('<text class="flab on" x="'+(cx-10)+'" y="'+(y0-14)+'" text-anchor="end" fill="var(--accent)">LESS likely</text>');
  s.push('<text class="flab on" x="'+(cx+10)+'" y="'+(y0-14)+'" text-anchor="start" fill="var(--madder)">MORE likely</text>');
  var h=(y1-y0)/rows.length;
  rows.forEach(function(r,i){
    var y=y0+i*h+4, bh=h-16, w=Math.abs(r[1])/50*half;
    var col = r[1]<0 ? "var(--accent)" : "var(--madder)";
    var x = r[1]<0 ? cx-w : cx;
    s.push('<rect x="'+x.toFixed(1)+'" y="'+y.toFixed(1)+'" width="'+w.toFixed(1)+'" height="'+bh.toFixed(1)+'" rx="3" fill="'+col+'"/>');
    s.push('<text class="flab on" x="'+(L-10)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="end">'+r[0]+'</text>');
    var lx = r[1]<0 ? x-7 : x+w+7, anc = r[1]<0 ? "end" : "start";
    s.push('<text class="flab on" x="'+lx.toFixed(1)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="'+anc+'" fill="'+col+'">'+(r[1]>0?"+":"")+r[1]+'%</text>');
    s.push('<text class="flab" x="'+(W-12)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="end">'+r[2]+'</text>');
  });
  s.push('<text class="flab" x="12" y="'+(H-8)+'" text-anchor="start">Cervical cancer is left off: it rises only alongside a persistent HPV infection.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.breastAbsolute=function(){
  var W=660,H=250,L=56,R=20,T=40,B=56;
  var x0=L,x1=W-R,y0=T,y1=H-B;
  var bars=[["Started the pill at 16–20",8,"about 1 in 12,500"],["Started the pill at 35–39",265,"about 1 in 377"]];
  var s=[sOpen(W,H,"Extra breast cancers over 15 years, by the age the pill was started")];
  [0,100,200,300].forEach(function(v){
    var y=y1-(y1-y0)*v/300;
    s.push('<line x1="'+x0+'" y1="'+y.toFixed(1)+'" x2="'+x1+'" y2="'+y.toFixed(1)+'" stroke="var(--line)"/>');
    s.push('<text class="flab" x="'+(x0-8)+'" y="'+(y+3).toFixed(1)+'" text-anchor="end">'+v+'</text>');
  });
  var w=(x1-x0)/2;
  bars.forEach(function(b,i){
    var h=(y1-y0)*b[1]/300;
    var col = i ? "var(--madder)" : "var(--accent)";
    s.push('<rect x="'+(x0+i*w+66).toFixed(1)+'" y="'+(y1-h).toFixed(1)+'" width="'+(w-132).toFixed(1)+'" height="'+Math.max(h,3).toFixed(1)+'" rx="4" fill="'+col+'"/>');
    s.push('<text class="val" x="'+(x0+i*w+w/2).toFixed(1)+'" y="'+(y1-h-9).toFixed(1)+'" text-anchor="middle" style="fill:'+col+'">'+b[1]+'</text>');
    s.push('<text class="flab on" x="'+(x0+i*w+w/2).toFixed(1)+'" y="'+(y1+18)+'" text-anchor="middle">'+b[0]+'</text>');
    s.push('<text class="flab" x="'+(x0+i*w+w/2).toFixed(1)+'" y="'+(y1+32)+'" text-anchor="middle">'+b[2]+'</text>');
  });
  s.push('<text class="flab on" x="'+x0+'" y="'+(y0-20)+'" text-anchor="start">Extra breast cancers per 100,000 women, over 15 years, after five years of use</text>');
  s.push('<text class="flab" x="12" y="'+(H-8)+'" text-anchor="start">Same pill, same relative risk. Only the starting age changed.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.vteBars=function(){
  var W=660,H=272,L=214,R=48,T=40,B=40;
  var x0=L,x1=W-R,y0=T,y1=H-B, MAX=70;
  var rows=[["Nothing, and not pregnant",2,2,"var(--ink-2)"],
            ["Progestogen-only pill",2,2,"var(--accent)"],
            ["Pill: levonorgestrel group",5,7,"var(--accent)"],
            ["Pill: desogestrel group",9,12,"var(--ochre)"],
            ["Pregnancy",5,20,"var(--madder)"],
            ["First 6 weeks after birth",40,65,"var(--madder)"]];
  var s=[sOpen(W,H,"Clots per 10,000 women per year, comparing pills with pregnancy and the weeks after birth")];
  [0,10,20,30,40,50,60,70].forEach(function(v){
    var x=x0+(x1-x0)*v/MAX;
    s.push('<line x1="'+x.toFixed(1)+'" y1="'+(y0-6)+'" x2="'+x.toFixed(1)+'" y2="'+y1+'" stroke="var(--line)"/>');
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+v+'</text>');
  });
  var h=(y1-y0)/rows.length;
  rows.forEach(function(r,i){
    var y=y0+i*h+4, bh=h-12;
    var xa=x0+(x1-x0)*r[1]/MAX, xb=x0+(x1-x0)*r[2]/MAX;
    s.push('<rect x="'+xa.toFixed(1)+'" y="'+y.toFixed(1)+'" width="'+Math.max(xb-xa,3).toFixed(1)+'" height="'+bh.toFixed(1)+'" rx="3" fill="'+r[3]+'"/>');
    s.push('<text class="flab on" x="'+(x0-10)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="end">'+r[0]+'</text>');
    var lbl = r[1]===r[2] ? String(r[1]) : r[1]+"–"+r[2];
    s.push('<text class="flab on" x="'+(xb+8).toFixed(1)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="start" fill="'+r[3]+'">'+lbl+'</text>');
  });
  s.push('<text class="flab on" x="'+(x0-10)+'" y="'+(y0-16)+'" text-anchor="end">Clots per 10,000 women per year</text>');
  s.push('<text class="flab" x="12" y="'+(H-6)+'" text-anchor="start">Pregnancy carries about the same clot risk as the pill. The weeks after birth carry several times more.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.vteEthnicity=function(){
  var W=660,H=238,L=150,R=96,T=42,B=42;
  var x0=L,x1=W-R,y0=T,y1=H-B, MAX=3.6;
  var rows=[["White",3.23,"2.74–3.82"],["Black",2.90,"2.15–4.01"],
            ["South Asian",1.40,"1.08–1.86"],["East Asian",0.81,"0.58–1.18"]];
  var s=[sOpen(W,H,"Clot rates in women by ancestry, measured inside one health system")];
  [0,1,2,3].forEach(function(v){
    var x=x0+(x1-x0)*v/MAX;
    s.push('<line x1="'+x.toFixed(1)+'" y1="'+(y0-6)+'" x2="'+x.toFixed(1)+'" y2="'+y1+'" stroke="var(--line)"/>');
    s.push('<text class="flab" x="'+x.toFixed(1)+'" y="'+(y1+16)+'" text-anchor="middle">'+v+'</text>');
  });
  var h=(y1-y0)/rows.length;
  rows.forEach(function(r,i){
    var y=y0+i*h+4, bh=h-14, w=(x1-x0)*r[1]/MAX;
    var col = i<2 ? "var(--ink-2)" : "var(--accent)";
    s.push('<rect x="'+x0+'" y="'+y.toFixed(1)+'" width="'+w.toFixed(1)+'" height="'+bh.toFixed(1)+'" rx="3" fill="'+col+'"/>');
    s.push('<text class="flab on" x="'+(x0-10)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="end">'+r[0]+'</text>');
    s.push('<text class="flab on" x="'+(x0+w+8).toFixed(1)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="start" fill="'+col+'">'+r[1].toFixed(2)+'</text>');
    s.push('<text class="flab" x="'+(x0+w+46).toFixed(1)+'" y="'+(y+bh/2+4).toFixed(1)+'" text-anchor="start">'+r[2]+'</text>');
  });
  s.push('<text class="flab on" x="12" y="'+(y0-16)+'" text-anchor="start">Clots per 1,000 women per year</text>');
  s.push('<text class="flab" x="12" y="'+(H-8)+'" text-anchor="start">1.2 million immigrants to Ontario: same doctors, same coding. Ancestry inferred from country of origin.</text>');
  s.push("</svg>");
  return s.join("");
};

FIG.twoDirections=function(){
  var s=[sOpen(660,250,"Lower clot risk but higher brain-bleed baseline in East Asian populations")];
  function panel(x,col,title,arrow,lines){
    var g=['<rect x="'+x+'" y="26" width="276" height="188" rx="10" fill="'+col+'" opacity="0.10" stroke="'+col+'" stroke-width="2"/>'];
    g.push('<text class="flab on" x="'+(x+138)+'" y="52" text-anchor="middle" fill="'+col+'">'+title+'</text>');
    var ay=84;
    if(arrow==="down") g.push('<path d="M'+(x+138)+' 66 L'+(x+138)+' 102 M'+(x+126)+' 90 L'+(x+138)+' 104 L'+(x+150)+' 90" fill="none" stroke="'+col+'" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/>');
    else g.push('<path d="M'+(x+138)+' 104 L'+(x+138)+' 68 M'+(x+126)+' 80 L'+(x+138)+' 66 L'+(x+150)+' 80" fill="none" stroke="'+col+'" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/>');
    lines.forEach(function(t,i){
      g.push('<text class="flab" x="'+(x+138)+'" y="'+(130+i*18)+'" text-anchor="middle">'+t+'</text>');
    });
    return g.join("");
  }
  s.push(panel(16,"var(--accent)","CLOTS IN VEINS — LOWER","down",
    ["East Asian rate is about a quarter","of the White rate in the same country.",
     "Factor V Leiden, the main clot gene","in Europeans, is 0.45% in Asian-Americans","against 5.27% in Caucasian-Americans."]));
  s.push(panel(368,"var(--madder)","BLEEDS IN THE BRAIN — HIGHER","up",
    ["Brain haemorrhage runs about twice","the White rate: 51.8 against 24.2","per 100,000 people a year.",
     "In China 37–55% of strokes are bleeds,","against 6.5–19.6% in the West."]));
  s.push('<text class="flab on" x="330" y="236" text-anchor="middle">Same person, opposite directions. The reassurance about clots does not transfer to the brain.</text>');
  s.push("</svg>");
  return s.join("");
};
