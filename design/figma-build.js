const collection = $fig.varCollection({name:'VoxSurfer / Primitives',modes:['Dark']});
const c = {};
for (const [k,v] of Object.entries({background:'#1C2128',panel:'#252B33',recess:'#151A20',edge:'#39424E',text:'#E8EAED',muted:'#929BA8',accent:'#55DCC5',amber:'#EEB55D',thumb:'#576370'})) c[k]=collection.colorVar({name:k,values:{Dark:v}});
const space=collection.numVar({name:'space/16',values:{Dark:16}});
const radius=collection.numVar({name:'radius/panel',values:{Dark:16}});
const smallRadius=collection.numVar({name:'radius/control',values:{Dark:8}});
const solid=v=>[{type:'SOLID',color:v}];
const rgb=hex=>({r:parseInt(hex.slice(1,3),16)/255,g:parseInt(hex.slice(3,5),16)/255,b:parseInt(hex.slice(5,7),16)/255});
const raised=$fig.effectStyle({name:'VoxSurfer / Raised',effects:[{type:'DROP_SHADOW',color:{r:0,g:0,b:0,a:.40},offset:{x:5,y:6},radius:12,spread:0,visible:true,blendMode:'NORMAL'},{type:'DROP_SHADOW',color:{r:1,g:1,b:1,a:.035},offset:{x:-3,y:-3},radius:7,spread:0,visible:true,blendMode:'NORMAL'}]});
const inset=$fig.effectStyle({name:'VoxSurfer / Recessed',effects:[{type:'INNER_SHADOW',color:{r:0,g:0,b:0,a:.65},offset:{x:2,y:3},radius:6,spread:0,visible:true,blendMode:'NORMAL'}]});
const panelElevation=$fig.getStyle('5d2da3ae97da251c1fedb2c392d4afe54c282a00');
const t=(s,x,y,size=12,col=c.text,style='Regular',w)=>$fig.text({name:s,characters:s,x,y,fontName:{family:'Inter',style},fontSize:size,fills:solid(col),...(w?{width:w}:{} )});
const rect=(name,x,y,w,h,col,rad=0,effects)=>$fig.rectangle({name,x,y,width:w,height:h,cornerRadius:rad,fills:solid(col),...(effects?{effects}:{} )});
const frame=(name,x,y,w,h,children)=>$fig.frame({name,x,y,width:w,height:h,cornerRadius:radius,fills:solid(c.panel),strokes:solid(c.edge),strokeWeight:1,effects:panelElevation},children);
const cap=$fig.component({name:'Fader cap',x:1100,y:0,width:68,height:36,cornerRadius:smallRadius,fills:solid(c.thumb),strokes:solid(c.edge),strokeWeight:1,effects:raised},[
 rect('Top bevel',3,3,62,1,c.muted),rect('Grip 1',12,11,44,1,c.edge),rect('Position line',6,17,56,2,c.accent),rect('Grip 2',12,25,44,1,c.edge)
]);
const knob=$fig.component({name:'Sensitivity knob',x:1100,y:80,width:88,height:88,fills:[]},[
 $fig.ellipse({name:'Knob recess',x:0,y:0,width:88,height:88,fills:solid(c.recess),effects:inset}),
 $fig.ellipse({name:'Knob rim',x:7,y:7,width:74,height:74,fills:solid(c.edge),effects:raised}),
 $fig.ellipse({name:'Knob face',x:11,y:11,width:66,height:66,fills:solid(c.panel)}),
 rect('Indicator',42,15,4,18,c.accent,2)
]);
const btn=$fig.component({name:'Mode button',x:1100,y:200,width:72,height:30,cornerRadius:smallRadius,layoutMode:'HORIZONTAL',primaryAxisAlignItems:'CENTER',counterAxisAlignItems:'CENTER',fills:solid(c.recess),strokes:solid(c.edge),strokeWeight:1},[
 $fig.text({name:'Label',characters:'READ',fontName:{family:'Inter',style:'Medium'},fontSize:11,fills:solid(c.muted)}).textProp('Label')
]);
const display=$fig.component({name:'Value display',x:1100,y:260,width:90,height:38,cornerRadius:smallRadius,layoutMode:'HORIZONTAL',primaryAxisAlignItems:'CENTER',counterAxisAlignItems:'CENTER',fills:solid(c.recess),effects:inset},[
 $fig.text({name:'Value',characters:'0.0 dB',fontName:{family:'Inter',style:'Medium'},fontSize:17,fills:solid(c.text)}).textProp('Value')
]);
const children=[];
children.push(t('VoxSurfer',32,25,30,c.text,'Semi Bold'),t('VOCAL LEVEL RIDER',34,64,10,c.muted,'Medium'));
children.push(rect('Header divider',32,88,896,1,c.edge));
children.push($fig.autoLayout({name:'Preset selector',x:574,y:28,width:210,height:36,paddingLeft:space,paddingRight:space,cornerRadius:smallRadius,primaryAxisAlignItems:'SPACE_BETWEEN',counterAxisAlignItems:'CENTER',fills:solid(c.recess),effects:inset},[t('Default',0,0,12),t('PRESET',0,0,9,c.muted)]));
children.push($fig.instance(btn,{x:800,y:31,props:{Label:'BYPASS'}}));
children.push($fig.ellipse({name:'Active LED',x:900,y:43,width:8,height:8,fills:solid(c.accent)}));
const target=[];
target.push(t('TARGET',20,16,11,c.muted,'Semi Bold'),t('Set the level. Let it ride.',20,38,11,c.muted));
target.push(rect('Target well',218,37,492,10,c.recess,5,inset),rect('Target accent',218,40,294,4,c.accent,2));
for(let i=0;i<7;i++) target.push(t(String(-36+i*6),211+i*82,58,9,c.muted));
target.push(rect('Target thumb',500,26,24,32,c.thumb,5,raised),rect('Target index',510,32,3,19,c.accent,1));
target.push($fig.instance(display,{x:772,y:25,props:{Value:'−18.0 dB'}}));
children.push(frame('Target',32,104,896,88,target));
const detect=[t('DETECTION',20,20,11,c.muted,'Semi Bold')];
detect.push(t('VOCAL',32,62,10,c.text,'Medium'),t('MUSIC',144,62,10,c.text,'Medium'));
detect.push($fig.instance(knob,{x:20,y:87}),$fig.instance(knob,{x:132,y:87}));
detect.push(t('SENSITIVITY',27,188,9,c.muted),t('SENSITIVITY',139,188,9,c.muted));
detect.push(t('0.0 dB',47,211,12,c.text,'Medium'),t('0.0 dB',159,211,12,c.text,'Medium'));
detect.push(rect('Detection divider',20,247,200,1,c.edge));
detect.push(t('RESPONSE',20,269,10,c.muted,'Medium'));
detect.push($fig.instance(btn,{x:20,y:294,props:{Label:'FAST'}}),$fig.instance(btn,{x:100,y:294,props:{Label:'SLOW'}}));
detect.push($fig.ellipse({name:'Voice detected LED',x:20,y:341,width:5,height:5,fills:solid(c.accent)}),t('Vocal detected',34,335,10,c.muted));
children.push(frame('Detection',32,208,240,368,detect));
const rider=[t('RIDER',20,20,11,c.muted,'Semi Bold'),t('RANGE',22,60,9,c.muted),t('GAIN',174,60,9,c.muted)];
rider.push(rect('Range track',57,100,6,199,c.recess,3,inset),rect('Active range',58,128,4,141,c.accent,2));
rider.push(rect('Upper range stop',45,123,30,12,c.thumb,4,raised),rect('Lower range stop',45,263,30,12,c.thumb,4,raised));
rider.push(t('+6',18,126,10,c.text),t('−6',18,264,10,c.text));
rider.push(rect('Rider channel',184,86,16,220,c.recess,8,inset),rect('Rider rail',191,93,2,206,c.edge,1));
for(let i=0;i<=8;i++){const yy=88+i*27;rider.push(rect('Scale tick '+i,213,yy,12,1,c.edge),t(String(12-i*3),234,yy-6,9,c.muted));}
rider.push(rect('Zero line',158,196,65,1,c.muted));
rider.push($fig.instance(cap,{x:158,y:176}));
rider.push($fig.instance(display,{x:147,y:319,props:{Value:'+0.0 dB'}}));
rider.push(t('RANGE',293,89,9,c.muted),$fig.instance(display,{x:281,y:110,props:{Value:'+6.0 dB'}}),$fig.instance(display,{x:281,y:161,props:{Value:'−6.0 dB'}}));
rider.push(t('IDLE',311,238,9,c.muted),$fig.instance(display,{x:281,y:257,props:{Value:'0.0 dB'}}));
children.push(frame('Rider',288,208,400,368,rider));
const out=[t('OUTPUT',20,20,11,c.muted,'Semi Bold'),t('TRIM',49,60,9,c.muted),t('LEVEL',142,60,9,c.muted)];
out.push(rect('Output channel',59,86,14,220,c.recess,7,inset),rect('Output rail',65,93,2,206,c.edge,1));
for(let i=0;i<=8;i++) {const yy=88+i*27;out.push(rect('Output tick '+i,84,yy,9,1,c.edge),t(String(12-i*3),100,yy-6,9,c.muted));}
out.push($fig.instance(cap,{x:32,y:176}));
for(let ch=0;ch<2;ch++)for(let i=0;i<27;i++)out.push(rect('Meter '+ch+'/'+i,148+ch*13,90+i*8,8,5,i<8?c.edge:(i<11?c.amber:c.accent),1));
out.push($fig.instance(display,{x:22,y:319,props:{Value:'0.0 dB'}}),t('−18.2',143,327,13,c.muted,'Medium'));
children.push(frame('Output',704,208,224,368,out));
children.push($fig.autoLayout({name:'Automation',x:32,y:592,width:896,height:56,layoutMode:'HORIZONTAL',paddingLeft:20,paddingRight:20,itemSpacing:12,cornerRadius:radius,counterAxisAlignItems:'CENTER',fills:solid(c.panel),strokes:solid(c.edge),strokeWeight:1},[
 t('AUTOMATION',0,0,10,c.muted,'Semi Bold'),$fig.instance(btn,{props:{Label:'OFF'}}),$fig.instance(btn,{props:{Label:'READ'}}),$fig.instance(btn,{props:{Label:'WRITE'}}),t('Smooth moves. Natural vocals.',0,0,11,c.muted),t('VoxSurfer  /  1.0',0,0,10,c.muted)
]));
const screen=$fig.frame({name:'VoxSurfer / Main',x:0,y:0,width:960,height:680,fills:solid(c.background),cornerRadius:20,clipsContent:true},children);
await $fig.done();
const all=screen.node.findAll(()=>true);const counts={};for(const n of all)counts[n.type]=(counts[n.type]||0)+1;
return {frameId:screen.node.id,descendantCount:all.length,counts,fonts:[...new Set(all.filter(n=>n.type==='TEXT').map(n=>typeof n.fontName==='object'?n.fontName.family:'mixed'))],imageFilled:all.filter(n=>Array.isArray(n.fills)&&n.fills.some(p=>p.type==='IMAGE')).map(n=>({id:n.id,name:n.name,type:n.type,width:n.width,height:n.height})),componentIds:[cap.node.id,knob.node.id,btn.node.id,display.node.id],tokenCollection:collection.id};
