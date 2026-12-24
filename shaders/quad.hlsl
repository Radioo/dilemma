float4 pixels_to_clip : register(c0);

float2 sheet_size : register(c0);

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

float4 sheet_at(float2 uv)
{
    float2 across = ddx(uv);
    float2 down = ddy(uv);
    float texels_per_pixel = max(length(across * sheet_size), length(down * sheet_size));
    float spread = 0.25 * saturate(texels_per_pixel - 1.0) * saturate(2.0 - texels_per_pixel * 0.25);
    float2 near = (across + down) * spread;
    float2 far = (across - down) * spread;
    return (tex2D(sheet, uv + near) + tex2D(sheet, uv - near) + tex2D(sheet, uv + far) + tex2D(sheet, uv - far)) * 0.25;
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
    return sheet_at(pixel.uv) * pixel.color;
}

float4 recolored(Pixel pixel, float hue)
{
    float4 texel = sheet_at(pixel.uv);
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

float4 pink_main(Pixel pixel) : COLOR0
{
    return recolored(pixel, 0.94);
}

float4 gold_main(Pixel pixel) : COLOR0
{
    return recolored(pixel, 0.125);
}

float4 whitened_main(Pixel pixel) : COLOR0
{
    return float4(1.0, 1.0, 1.0, sheet_at(pixel.uv).a) * pixel.color;
}

float4 lettering_main(Pixel pixel) : COLOR0
{
    static const float darkest_letter = 0.4;
    static const float full_letter = 0.95;
    float4 texel = sheet_at(pixel.uv);
    float white = min(texel.r, min(texel.g, texel.b));
    return float4(1.0, 1.0, 1.0, texel.a * saturate((white - darkest_letter) / (full_letter - darkest_letter))) * pixel.color;
}

float4 greyed_main(Pixel pixel) : COLOR0
{
    float4 texel = sheet_at(pixel.uv);
    float most = max(texel.r, max(texel.g, texel.b));
    return float4(most, most, most, texel.a) * pixel.color;
}

float4 inked_main(Pixel pixel) : COLOR0
{
    static const float full_ink = 0.4;
    static const float no_ink = 0.7;
    float4 texel = sheet_at(pixel.uv);
    float most = max(texel.r, max(texel.g, texel.b));
    return float4(0.0, 0.0, 0.0, texel.a * saturate((no_ink - most) / (no_ink - full_ink))) * pixel.color;
}
