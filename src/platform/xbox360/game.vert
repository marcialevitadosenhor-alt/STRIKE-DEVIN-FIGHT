#version 450
// Vertices ja projetados em espaco de recorte; so repassa posicao e cor.
layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_color;
layout(location = 0) out vec3 v_color;
void main()
{
	gl_Position = vec4(a_position, 1.0);
	v_color = a_color;
}
