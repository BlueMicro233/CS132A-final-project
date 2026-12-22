#version 460 core
in vec2 textureCoordinate;
uniform sampler2D renderedImage;
out vec4 fragmentColor;

void main()
{
    fragmentColor = texture(renderedImage, textureCoordinate);
}
