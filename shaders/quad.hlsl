float4 pixels_to_clip : register(c0);

sampler2D sheet : register(s0);

struct Corner
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

struct Pixel
{
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

struct PlacedPixel
{
    float4 position : POSITION;
    Pixel pixel;
};

PlacedPixel vertex_main(Corner corner)
{
    PlacedPixel placed;
    placed.position = float4(corner.position * pixels_to_clip.xy + pixels_to_clip.zw, 0.0, 1.0);
    placed.pixel.uv = corner.uv;
    placed.pixel.color = corner.color;
    return placed;
}

float hue_of(float3 color, float most, float range)
{
    float3 part = color.gbr - color.brg;
    float third = most == color.r ? part.x / range : most == color.g ? 2.0 + part.y / range : 4.0 + part.z / range;
    return frac(third / 6.0);
}

float3 green_to(float target, float3 color)
{
    static const float green = 0.24;
    static const float least_range = 0.004;
    float most = max(color.r, max(color.g, color.b));
    float range = most - min(color.r, min(color.g, color.b));
    float hue = hue_of(color, most, max(range, least_range));
    float amount = range < least_range ? 0.0 : smoothstep(0.14, 0.17, hue) * (1.0 - smoothstep(0.44, 0.5, hue));
    float3 wheel = saturate(abs(frac(target + (hue - green) * 0.35 + float3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0) - 1.0);
    return lerp(color, most - range + range * wheel, amount);
}

float4 pixel_main(Pixel pixel) : COLOR0
{
    return tex2D(sheet, pixel.uv) * pixel.color;
}

float4 recolored(Pixel pixel, float hue)
{
    float4 texel = tex2D(sheet, pixel.uv);
    return float4(green_to(hue, texel.rgb), texel.a) * pixel.color;
}

float4 blue_main(Pixel pixel) : COLOR0
{
    return recolored(pixel, 0.555);
}

float4 magenta_main(Pixel pixel) : COLOR0
{
    return recolored(pixel, 0.855);
}

float4 whitened_main(Pixel pixel) : COLOR0
{
    return float4(1.0, 1.0, 1.0, tex2D(sheet, pixel.uv).a) * pixel.color;
}

float4 lettering_main(Pixel pixel) : COLOR0
{
    static const float darkest_letter = 0.45;
    static const float full_letter = 0.85;
    float4 texel = tex2D(sheet, pixel.uv);
    float white = min(texel.r, min(texel.g, texel.b));
    return float4(1.0, 1.0, 1.0, texel.a * smoothstep(darkest_letter, full_letter, white)) * pixel.color;
}
