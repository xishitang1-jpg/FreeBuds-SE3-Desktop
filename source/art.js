const fs=require("fs");
function file(key,w,h,inner){
fs.writeFileSync(key+'.svg',`<svg xmlns="http://www.w3.org/2000/svg" width="${w*2}" height="${h*2}" viewBox="0 0 ${w} ${h}" font-family="Inter, Noto Sans CJK SC" text-anchor="middle">${inner}</svg>`)}
file('mark',153,42,'<text x="76.5" y="35" fill="#fff" font-size="35" letter-spacing=".9" font-weight="700">HUAWEI</text>');
const row=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('');
file('card',388,652,row(2,i=>{
let text=i?'#fafbfe':'#15171b',muted=i?'#b2b4be':'#757781',fill=i?'#ffffff':'#0a1734';
return `<g transform="translate(0 ${326*i})">
<defs>
<linearGradient id="paper${i}" x2=".18" y2="1"><stop stop-color="${i?'#34353a':'#ffffff'}"/><stop offset="1" stop-color="${i?'#202125':'#f5f6f9'}"/></linearGradient>
<radialGradient id="pool${i}"><stop stop-color="${i?'#56575c':'#fff'}" stop-opacity=".8"/><stop offset="1" stop-color="${i?'#38393e':'#edf1f7'}" stop-opacity="0"/></radialGradient>
<filter id="blur${i}" x="-.3" y="-.4" width="1.6" height="1.8"><feGaussianBlur stdDeviation="8"/></filter>
<filter id="small${i}" x="-.8" y="-4" width="2.6" height="9"><feGaussianBlur stdDeviation="4 2.7"/></filter>
<clipPath id="mask${i}"><rect x="22" y="22" width="344" height="282" rx="33"/></clipPath>
</defs>
<rect x="24" y="28" width="340" height="278" rx="31" filter="url(#blur${i})" fill="#0a1022" opacity="${i?.45:.22}"/>
<rect x="22.5" y="22.5" width="343" height="281" rx="32.5" fill="url(#paper${i})" stroke="${i?'#626267':'#fff'}"/>
<g clip-path="url(#mask${i})"><ellipse cx="177" cy="142" rx="245" ry="112" fill="url(#pool${i})"/></g>
<text x="194" y="68" fill="${text}" font-weight="600" font-size="20.5" letter-spacing="-.7">FreeBuds SE 3</text>
<circle cx="338" cy="50" r="11.5" fill="${fill}" opacity="${i?.12:.06}"/>
<path d="M334.5 46.5l7 7m0 -7l-7 7" stroke="${muted}" stroke-width="1.5" stroke-linecap="round"/>
<path d="M201 105v96" stroke="${fill}" opacity=".1" stroke-width=".75"/>
${[82,154,278].map((x,j)=>`<text x="${x}" y="280" fill="${muted}" font-family="Noto Sans CJK SC" font-size="12">${['左耳','右耳','充电盒'][j]}</text>`).join('')}
</g>`}));
const words=['正在查找耳机','点按以配对耳机','点按以连接耳机','正在读取电量','已连接','暂未读到电量，正在重试','点按以检查蓝牙设置','已连接 · 充电盒暂无数据','等待耳机上报电量','充电盒显示最近上报的电量','正在刷新…','已刷新'];
file('strip',246,20*words.length,words.map((s,i)=>`<text x="123" y="${20*i+14}" font-size="12.5" font-family="Noto Sans CJK SC" fill="white">${s}</text>`).join(''));
file('digits',640,264,row(102,i=>`<text x="${(i%10)*64+32}" y="${Math.floor(i/10)*24+18.5}" font-size="17" font-weight="500" letter-spacing="-.45" fill="white">${i===101?'– –':i+'%'}</text>`));
file('icon',16,16,`<defs><linearGradient id="g" x2=".25" y2="1"><stop stop-color="#67c5ff"/><stop offset="1" stop-color="#185ced"/></linearGradient></defs><rect width="16" height="16" rx="5" fill="url(#g)"/><g fill="#fff"><path id="ear" d="M3 10.8V5a2 2 0 0 1 4 0v.5A1.9 1.9 0 0 1 5.1 7.4v3.4a1.05 1.05 0 0 1-2.1 0Z"/><path d="M13 10.8V5a2 2 0 0 0-4 0v.5a1.9 1.9 0 0 0 1.9 1.9v3.4a1.05 1.05 0 0 0 2.1 0Z"/></g>`);
