/* Copia a imagem sem mudar nada; quem amplia é o nitido.glslp. */
#if defined(VERTEX)
attribute vec4 VertexCoord;
attribute vec4 TexCoord;
varying vec2 pos;
uniform mat4 MVPMatrix;
void main()
{
	gl_Position = MVPMatrix * VertexCoord;
	pos = TexCoord.xy;
}
#elif defined(FRAGMENT)
#ifdef GL_ES
precision mediump float;
#endif
uniform sampler2D Texture;
varying vec2 pos;
void main()
{
	gl_FragColor = vec4(texture2D(Texture, pos).rgb, 1.0);
}
#endif
