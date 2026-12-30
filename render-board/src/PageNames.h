#pragma once
#include <Arduino.h>
// JavaScript both phone pages load (/names.js): what the shaders are called on
// the page (a shader is a paintbrush). The code, serial log and the saved
// settings keep the code names (PaletteUtils::shaderName).
//   paint(name, color)  "Scatter" -> "Digital Glitter"; also inside
//                       "Box · Scatter" and "Scatter + Party".
static const char PAGE_NAMES_JS[] PROGMEM = R"JS(const PAINT={'Solid':'One Color','Uniform Cycle':'Rainbow Cycle','Spatial Gradient':'Spread','Linear Flow':'Flowing Spread',
 'Noise Field':'Clouds','Scatter':'Digital Glitter','Distance Field':'Lava Blobs','Hiphotic':'Woven Rainbow',
 'Distortion Waves':'Ripples','Soap':'Soap Swirl','Gradient Cycle':'Climbing Colors'};
function paint(s,color){
 if(!s)return'';let a='',b='';if(s.startsWith('Box · ')){a='Box · ';s=s.slice(6)}
 const m=s.match(/^(.+?)( \+ (.*))$/);if(m){s=m[1];b=m[2];color=m[3]}
 return a+(s=='Uniform Cycle'&&color&&!/rainbow/i.test(color)?'Color Cycle':PAINT[s]||s)+b;
}
)JS";
