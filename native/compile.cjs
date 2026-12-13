const glslang = require('@webgpu/glslang')();
const fs = require('fs');
for (const [file,stage] of [['terrain.vert','vertex'],['terrain.frag','fragment']]) {
 const code = glslang.compileGLSL(fs.readFileSync(file,'utf8'),stage);
 fs.writeFileSync(file+'.spv',Buffer.from(code.buffer,code.byteOffset,code.byteLength));
}
