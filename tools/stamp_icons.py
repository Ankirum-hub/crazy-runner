"""The 24 stamps of the stamp book (src/core/stamps.h), drawn for tools/paint_ui.py on a square of 100: one ink, the paper shows
through. Each place: frame (0 round, 1 square, 2 flower), name in Japanese, picture. F fills an SVG path, S strokes one, E and
R cut the same out of the ink, C is a disc and H a hole. The order is the one of PlaceId in src/core/places.h."""
STAMPS = r"""
const {STAMP,stamp}=(()=>{ const STAMP=[
[0,'東京',()=>{F('M47 14H53L56 44H44Z');F('M42 42H58V47H42Z');S(5,'M46 46Q42 66 32 82M54 46Q58 66 68 82');S(3,'M44 54H56M41 64H59M45 47L58 64M55 47L42 64');S(4,'M37 74Q50 60 63 74')}],
[0,'田舎',()=>{F('M50 18L84 44H76V60H24V44H16Z');E('M34 46H46V60H34ZM54 46H66V54H54Z');S(4,'M14 68H86M10 77H90M20 86H80');for(let x=20;x<84;x+=9)S(2.6,`M${x} 66V61M${x-3} 75V70`)}],
[0,'富士',()=>{C(70,28,9);F('M38 32H60L92 80H8Z');R(5,'M28 50L36 44L42 53L50 44L57 53L64 44L72 51');S(4,'M22 88H78')}],
[1,'小町',()=>{F('M14 46L32 30L50 46V80H14Z');F('M54 54L70 42L86 54V80H54Z');E('M22 52H30V60H22ZM35 52H43V60H35ZM28 66H37V80H28ZM62 60H78V68H62Z');S(4,'M60 80V16M50 22H70M52 30H68')}],
[2,'北海道',()=>{for(let k=0;k<6;k++){g.save();g.translate(50,50);g.rotate(k*Math.PI/3);S(5,'M0 0V-37M-9 -34L0 -25L9 -34M-8 -21L0 -13L8 -21');g.restore()}C(50,50,6)}],
[0,'大阪',()=>{C(50,38,23);S(8,'M36 54Q34 72 20 72M45 58Q46 76 36 84M55 58Q54 76 64 84M64 54Q66 72 80 72');H(42,38,5);H(58,38,5);C(42,39,2.4);C(58,39,2.4);R(3.5,'M45 50Q50 55 55 50')}],
[0,'瀬戸内',()=>{S(5,'M30 22V70M70 22V70M10 60H90');S(3,'M8 46Q22 44 30 24Q50 70 70 24Q78 44 92 46M40 40V60M50 47V60M60 40V60M20 40V60M80 40V60');S(4,'M14 76Q22 70 30 76T46 76T62 76T78 76M26 86Q34 80 42 86T58 86T74 86')}],
[2,'伊東',()=>{S(7,'M34 26Q26 36 34 44T34 60M50 18Q42 30 50 40T50 60M66 26Q58 36 66 44T66 60');S(8,'M26 52Q10 62 22 74Q50 90 78 74Q90 62 74 52')}],
[0,'京都',()=>{F('M48 10H52V20H48Z');for(const [y,w] of [[18,20],[36,26],[54,32]]){F(`M50 ${y}L${50+w} ${y+11}L${50+w+3} ${y+8}V${y+13}H${50-w-3}V${y+8}L${50-w} ${y+11}Z`);F(`M${50-w+9} ${y+13}H${50+w-9}V${y+20}H${50-w+9}Z`)}F('M22 76H78V84H22Z');E('M46 68H54V76H46Z')}],
[1,'姫路',()=>{F('M50 12L64 26H36ZM38 26H62V34H38ZM28 40L38 32H62L72 40ZM34 40H66V50H34ZM20 58L32 48H68L80 58ZM26 58H74V68H26Z');F('M22 70H78L86 88H14Z');E('M44 28H48V33H44ZM52 28H56V33H52ZM40 43H45V48H40ZM55 43H60V48H55ZM34 60H40V66H34ZM60 60H66V66H60Z');R(2,'M18 79H82')}],
[0,'名古屋',()=>{F('M26 78Q18 56 36 48Q54 42 54 26L42 14Q56 16 60 22Q68 12 80 16Q70 22 68 32Q70 58 56 72Q46 82 26 78Z');H(34,66,4);C(34,66,1.8);R(3,'M46 74Q40 64 46 54M54 66Q50 58 56 50M61 54Q57 48 63 42');S(4,'M20 86H80')}],
[0,'盛岡',()=>{F('M22 52Q22 40 50 40Q78 40 78 52Q80 78 62 82H38Q20 78 22 52Z');F('M78 50L92 42L94 48L80 62Z');S(5,'M28 42Q30 14 50 14Q70 14 72 42');F('M38 38Q50 30 62 38Z');C(50,31,4);for(let y=52;y<76;y+=8)for(let x=32+(y%16?4:0);x<72;x+=8)H(x,y,1.9)}],
[2,'函館',()=>{F('M50 10L70 34H60V58H40V34H30Z');S(4.5,'M42 58Q42 74 32 84M47 58V86M53 58V86M58 58Q58 74 68 84M40 56Q24 66 20 80M60 56Q76 66 80 80');H(45,49,3.4);H(55,49,3.4)}],
[0,'青森',()=>{F('M50 34Q32 22 22 40Q14 62 34 80Q42 86 50 81Q58 86 66 80Q86 62 78 40Q68 22 50 34Z');S(5,'M50 34Q48 22 54 14');F('M54 24Q64 10 78 16Q72 30 54 24Z');R(4.5,'M31 46Q28 56 35 66')}],
[1,'白川郷',()=>{F('M50 10L90 78H80L50 28L20 78H10Z');F('M50 34L76 80H24Z');E('M42 56H58V63H42ZM44 70H56V80H44Z');R(2.4,'M36 66H64');S(4,'M8 86H92')}],
[0,'榛名',()=>{F('M50 12L92 82H8Z');R(6.5,'M34 82Q74 78 62 70Q32 66 38 58Q62 55 57 48Q46 45 50 34')}],
[2,'四国',()=>{S(7,'M50 50Q56 44 60 52Q62 64 48 64Q34 62 36 46Q40 32 56 34Q74 38 74 56Q70 78 46 78Q22 74 22 48Q28 20 56 20Q74 22 82 34')}],
[0,'福岡',()=>{F('M14 50H86Q84 76 64 82H36Q16 76 14 50Z');S(5,'M26 44Q30 34 38 44M38 44Q46 32 54 44');C(66,38,11);R(3,'M66 38Q70 34 71 39Q68 45 62 41Q60 33 67 31');S(4,'M44 36L78 10M52 38L86 18');R(3.4,'M22 60Q28 54 34 60T46 60T58 60T70 60T78 60')}],
[0,'長崎',()=>{F('M4 58V46Q28 42 34 32H66Q72 42 96 46V58Z');E('M14 58A15 13 0 0 1 46 58ZM54 58A15 13 0 0 1 86 58Z');F('M4 46H14V72H4ZM46 46H54V72H46ZM86 46H96V72H86Z');S(3.4,'M34 32V22M50 32V22M66 32V22M30 24H70M8 46V37M92 46V37M8 38L32 25M92 38L68 25');S(4,'M10 80Q18 74 26 80T42 80T58 80T74 80T90 80')}],
[2,'鹿児島',()=>{F('M36 44L44 48L50 43L58 48L64 44L88 74H12Z');C(46,30,10);C(60,24,12);C(74,31,8);C(53,37,7);R(4,'M46 52L40 66M56 52L62 68');S(4,'M14 84Q22 78 30 84T46 84T62 84T78 84')}],
[0,'沖縄',()=>{F('M50 26Q72 30 70 54Q66 74 50 78Q34 74 30 54Q28 30 50 26Z');C(50,18,8);F('M32 36Q14 30 10 46Q22 50 31 48ZM68 36Q86 30 90 46Q78 50 69 48ZM36 68Q24 72 24 84Q36 84 42 74ZM64 68Q76 72 76 84Q64 84 58 74Z');R(3,'M50 34L60 42V56L50 64L40 56V42ZM50 34V27M60 42L68 38M60 56L67 62M50 64V77M40 56L33 62M40 42L32 38')}],
[0,'横浜',()=>{S(4.5,'M80 46A30 30 0 1 1 20 46A30 30 0 1 1 80 46');for(let k=0;k<8;k++){const a=k*Math.PI/4;S(2.4,`M50 46L${50+30*Math.cos(a)} ${46+30*Math.sin(a)}`);C(50+30*Math.cos(a),46+30*Math.sin(a),5.4)}C(50,46,6);S(5,'M50 46L32 86M50 46L68 86M24 86H76')}],
[1,'湾岸',()=>{F('M28 44L34 26H66L72 44Q82 46 82 54V70H18V54Q18 46 28 44Z');E('M35 43L39 32H61L65 43Z');H(29,56,5);H(71,56,5);E('M42 53H58V59H42Z');F('M22 70H34V80H22ZM66 70H78V80H66Z');S(4,'M8 86H92')}],
[0,'浜松',()=>{S(12,'M30 26Q66 20 62 38Q32 44 36 58Q46 70 76 60');C(27,27,9);F('M70 53L90 50L78 68Z');H(25,25,2.6);R(2.4,'M36 32Q40 36 46 33M34 50Q40 56 46 52M54 66Q58 60 64 63');S(4,'M16 80Q24 74 32 80T48 80T64 80T80 80')}],
];
function stamp(q,z,big){ // z pixels; the large one carries the name
 g=q;const F0=STAMP[big>>1],[kind,name,art]=F0;g.scale(z/100,z/100);g.lineJoin=g.lineCap='round';
 const edge=(r,w)=>{g.lineWidth=w;g.beginPath();
  if(kind==0)g.arc(50,50,r,0,TAU);else if(kind==1)g.roundRect(50-r,50-r,2*r,2*r,r*.28);
  else for(let i=0;i<=96;i++){const a=i/96*TAU,s=r*(.955+.045*Math.cos(a*12));g.lineTo(50+s*Math.cos(a),50+s*Math.sin(a))}
  if(kind!=1)g.closePath();g.stroke()};
 const wide=big&1;edge(47,wide?3.4:5);if(wide)edge(42,1.4);
 const s=wide?.60:.76;g.save();g.translate(50,wide?41:50);g.scale(s,s);g.translate(-50,-50);art();g.restore();
 if(wide){g.globalCompositeOperation='source-over';g.fillStyle='#fff';g.font='700 '+(name.length>2?13.5:16.5)+'px IPAGothic,"MS Gothic","Hiragino Sans"';g.textAlign='center';g.fillText(name,50,81);g.lineWidth=.45;g.strokeStyle='#fff';g.strokeText(name,50,81)}
}
let g;
const ink=(op,f)=>{g.globalCompositeOperation=op;f();g.globalCompositeOperation='source-over'};
const F=p=>g.fill(new Path2D(p)),S=(w,p)=>{g.lineWidth=w;g.stroke(new Path2D(p))},E=p=>ink('destination-out',()=>F(p)),R=(w,p)=>ink('destination-out',()=>S(w,p));
const C=(x,y,r)=>{g.beginPath();g.arc(x,y,r,0,TAU);g.fill()},H=(x,y,r)=>ink('destination-out',()=>C(x,y,r));
return {STAMP,stamp}})();
"""
