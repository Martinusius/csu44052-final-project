#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 lightPovCoords;

out vec3 finalColor;

uniform int material;
uniform vec3 moonDirection;
uniform vec3 objectPosition;
uniform vec3 objectScale;
uniform vec3 cameraPosition;
uniform float time;
uniform sampler2D depthMap;
uniform sampler2D snowTexture;
uniform sampler2D villageTexture;
uniform sampler2D sceneGrid;

const int SNOW = 0;
const int WALL = 1;
const int ROOF = 2;
const int TREE = 3;
const int ICE = 4;
const int SKY = 5;
const int METAL = 6;
const int LAMP = 7;
const int CHRISTMAS_TREE = 8;

const int SHAPE_NONE = 0;
const int SHAPE_BOX = 1;
const int SHAPE_ROOF = 2;
const int SHAPE_ROTATED_ROOF = 3;
const int SHAPE_TREE = 4;

const vec3 moonColor = vec3(0.55, 0.68, 1.0);
const vec3 iceColor = vec3(0.10, 0.17, 0.26);
const vec3 redPaint = vec3(0.93, 0.18, 0.13);
const vec3 brownPaint = vec3(0.83, 0.54, 0.30);
const vec3 metalColor = vec3(0.08);
const vec3 stoneColor = vec3(0.5, 0.47, 0.45);
const vec3 doorColor = vec3(0.4, 0.2, 0.1);
const vec3 windowColor = vec3(2.4, 1.35, 0.55);
const vec3 lampColor = vec3(4.0, 2.6, 1.2);
const vec3 goldBulb = vec3(2.6, 1.9, 0.9);
const vec3 redBulb = vec3(2.6, 0.15, 0.1);
const float bulbGrid = 3.0;
const float bulbRadius = 0.25;
const vec3 horizonColor = vec3(0.1, 0.19, 0.42);
const vec3 zenithColor = vec3(0.03, 0.06, 0.16);
const vec3 duskColor = vec3(0.5, 0.36, 0.4);
const vec3 mountainColor = vec3(0.25, 0.32, 0.5);
const vec3 auroraGreen = vec3(0.1, 1.0, 0.45);
const vec3 auroraPurple = vec3(0.6, 0.2, 1.0);

const float snowTiling = 0.2;
const float plankTiling = 0.4;
const float pavingTiling = 0.3;
const float streetCenter = 28.0;
const float streetHalfWidth = 1.5;
const float windowHalfWidth = 0.15;
const float windowHalfHeight = 0.3;
const float windowBarHalfWidth = 0.012;
const float windowBarHalfHeight = 0.024;
const float doorHalfWidth = 0.17;
const float doorTop = 0.3;
const float foundationTop = -0.75;
const float starGrid = 300.0;
const float starChance = 0.003;
const float moonEdge = 0.9993;
const float fogDistance = 110.0;
const float minReflection = 0.4;
const float lightRadius = 8.0;

const float CELL_SIZE = 8.0;
const float BLOCK_SIZE = CELL_SIZE * 4.0;
const int MAX_OBJECTS = 2;
const int GRID_SIZE = 32;
const int LIGHT_TEXEL = MAX_OBJECTS * 2;
const int TEXELS_PER_CELL = LIGHT_TEXEL + 2;
const int GRID_WIDTH = GRID_SIZE * TEXELS_PER_CELL;
const int MAX_CELLS = 24;
const float MAX_OBJECT_HEIGHT = 10.0;
const float MISS = 1e9;
const int TREE_LAYERS = 4;
const float LAYER_SPACING = 0.22;
const float LAYER_HEIGHT = 0.36;

const int SHADOW_RAYS = 8;
const float MOON_SIZE = 0.12;

struct Hit {
	float distance;
	vec3 normal;
	int material;
	vec3 position;
	vec3 scale;
};

vec3 getAlbedo(int mat, vec3 p, vec3 n, vec3 position, vec3 scale) {
	vec3 local = p - position;
	vec3 snow = texture(snowTexture, p.xz * snowTiling).rgb;

	if (mat == TREE || mat == CHRISTMAS_TREE) {
		float layer = fract(local.y / scale.y / 0.22); 
		if (layer < 0.15 + 0.12 * sin(local.x * 5.0) * sin(local.z * 5.0)) return snow;
		return vec3(0.03, 0.2, 0.07) * (1.0 - 0.6 * layer);
	}
	if (mat == ROOF && n.y > 0.05) return snow;
	if (mat == ROOF && n.y < -0.5) return vec3(0.15, 0.1, 0.07);
	if (mat == SNOW) {
		vec2 street = abs(mod(p.xz, BLOCK_SIZE) - streetCenter);
		float edge = streetHalfWidth + 0.15 * sin(p.x * 1.3) + 0.15 * sin(p.z * 1.7);
		float snowCover = clamp(2.0 * (min(street.x, street.y) - edge), 0.2, 1.0);
		float paving = texture(villageTexture, p.xz * pavingTiling).r;
		return mix(stoneColor * paving, snow, snowCover);
	}

	if (mat == ICE) return iceColor;
	if (mat == METAL || mat == LAMP) return metalColor;

	float planks = texture(villageTexture, vec2(p.x + p.z, p.y) * plankTiling).g;
	vec3 wallPosition = local / scale;

	if (mat == WALL && n.z > 0.5 && abs(wallPosition.x) < doorHalfWidth && wallPosition.y < doorTop) return doorColor;
	if (mat == WALL && wallPosition.y < foundationTop) return stoneColor * planks;

	return mix(redPaint, brownPaint, fract(position.x)) * planks;
}

bool isWindow(vec3 p, vec3 position, vec3 scale) {
	vec3 local = (p - position) / scale;
	float x = abs(fract(local.x + local.z) - 0.5);
	float y = abs(local.y);
	return x > windowBarHalfWidth && x < windowHalfWidth && y > windowBarHalfHeight && y < windowHalfHeight;
}

float random(vec3 p) {
	return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

vec3 getEmission(int mat, vec3 p, vec3 position, vec3 scale) {
	if (mat == LAMP) return lampColor;
	if (mat == WALL && isWindow(p, position, scale)) return windowColor;

	float bulbRandom = random(floor(p * bulbGrid));
	vec3 bulbCenter = vec3(0.25 + 0.5 * bulbRandom);

	if (mat == CHRISTMAS_TREE && distance(fract(p * bulbGrid), bulbCenter) < bulbRadius) {
		return bulbRandom < 0.3 ? redBulb : goldBulb;
	}

	return vec3(0.0);
}

Hit hitBox(vec3 origin, vec3 dir) {
	Hit hit;
	hit.distance = MISS;

	vec3 distance1 = (-1.0 - origin) / dir;
	vec3 distance2 = (1.0 - origin) / dir;
	vec3 enter = min(distance1, distance2);
	vec3 exit = max(distance1, distance2);

	float lastEnter = max(enter.x, max(enter.y, enter.z));
	float firstExit = min(exit.x, min(exit.y, exit.z));

	if (lastEnter > 0.0 && lastEnter < firstExit) {
		hit.distance = lastEnter;

		if (lastEnter == enter.x) hit.normal = vec3(-dir.x, 0.0, 0.0);
		else if (lastEnter == enter.y) hit.normal = vec3(0.0, -dir.y, 0.0);
		else hit.normal = vec3(0.0, 0.0, -dir.z);
	}

	return hit;
}

Hit hitRoof(vec3 origin, vec3 dir) {
	Hit hit;
	hit.distance = MISS;

	float distance = (-1.0 - origin.y) / dir.y;
	vec3 p = origin + dir * distance;
	if (distance > 0.0 && abs(p.x) < 1.0 && abs(p.z) < 1.0) {
		hit.distance = distance;
		hit.normal = vec3(0.0, -1.0, 0.0);
	}

	for (float side = -1.0; side <= 1.0; side += 2.0) {
		distance = (side - origin.x) / dir.x;
		p = origin + dir * distance;
		if (distance > 0.0 && distance < hit.distance && p.y > -1.0 && p.y + 2.0 * abs(p.z) < 1.0) {
			hit.distance = distance;
			hit.normal = vec3(side, 0.0, 0.0);
		}

		vec3 slope = vec3(0.0, 1.0, 2.0 * side);
		distance = (1.0 - dot(slope, origin)) / dot(slope, dir);
		p = origin + dir * distance;
		if (distance > 0.0 && distance < hit.distance && abs(p.x) < 1.0 && abs(p.y) < 1.0) {
			hit.distance = distance;
			hit.normal = slope;
		}
	}

	return hit;
}

Hit hitCone(vec3 origin, vec3 dir, float slope, float minY, float maxY) {
	Hit hit;
	hit.distance = MISS;

	float slope2 = slope * slope;
	float a = dir.x * dir.x + dir.z * dir.z - dir.y * dir.y * slope2;
	float b = origin.x * dir.x + origin.z * dir.z - origin.y * dir.y * slope2;
	float c = origin.x * origin.x + origin.z * origin.z - origin.y * origin.y * slope2;
	float discriminant = b * b - a * c;

	if (discriminant > 0.0) {
		for (float side = -1.0; side <= 1.0; side += 2.0) {
			float distance = (-b + side * sqrt(discriminant)) / a;
			vec3 p = origin + dir * distance;

			if (distance > 0.0 && distance < hit.distance && p.y > minY && p.y < maxY) {
				hit.distance = distance;
				hit.normal = vec3(p.x, -p.y * slope2, p.z);
			}
		}
	}

	return hit;
}

Hit hitTree(vec3 origin, vec3 dir) {
	Hit hit;
	hit.distance = MISS;

	for (int layer = 0; layer < TREE_LAYERS; ++layer) {
		float bottomY = layer * LAYER_SPACING;
		float topY = layer == TREE_LAYERS - 1 ? 1.0 : bottomY + LAYER_HEIGHT;
		float bottomRadius = 1.0 - bottomY;
		float topRadius = (1.0 - topY) * 0.4;

		float slope = (bottomRadius - topRadius) / (topY - bottomY);
		float tipY = bottomY + bottomRadius / slope;

		Hit layerHit = hitCone(origin - vec3(0.0, tipY, 0.0), dir, slope, bottomY - tipY, topY - tipY);
		if (layerHit.distance < hit.distance) hit = layerHit;
	}

	return hit;
}

vec3 swapXZ(vec3 v) {
	return vec3(v.z, v.y, v.x);
}

Hit hitRotatedRoof(vec3 origin, vec3 dir) {
	Hit hit = hitRoof(swapXZ(origin), swapXZ(dir));
	hit.normal = swapXZ(hit.normal);
	return hit;
}

Hit hitObject(vec3 origin, vec3 dir, int shape, vec3 position, vec3 scale) {
	origin = (origin - position) / scale;
	dir /= scale;

	Hit hit;
	if (shape == SHAPE_BOX) hit = hitBox(origin, dir);
	if (shape == SHAPE_ROOF) hit = hitRoof(origin, dir);
	if (shape == SHAPE_ROTATED_ROOF) hit = hitRotatedRoof(origin, dir);
	if (shape == SHAPE_TREE) hit = hitTree(origin, dir);

	hit.normal = normalize(hit.normal / scale);
	hit.position = position;
	hit.scale = scale;
	return hit;
}

vec4 readSceneGrid(int x, int y) {
	return texture(sceneGrid, vec2(x + 0.5, y + 0.5) / vec2(GRID_WIDTH, GRID_SIZE));
}

Hit trace(vec3 origin, vec3 dir) {
	Hit hit;
	hit.distance = MISS;
	float travelled = 0.0;

	for (int i = 0; i < MAX_CELLS; ++i) {
		vec3 p = origin + dir * travelled;
		if (travelled > hit.distance || p.y > MAX_OBJECT_HEIGHT) break;

		ivec2 cell = ivec2(floor(p.xz / CELL_SIZE));
		ivec2 gridCell = cell & (GRID_SIZE - 1);

		for (int j = 0; j < MAX_OBJECTS; ++j) {
			int x = gridCell.x * TEXELS_PER_CELL + j * 2;
			vec4 positionShape = readSceneGrid(x, gridCell.y);
			int shape = int(positionShape.w);
			if (shape == SHAPE_NONE) continue;

			vec4 scaleMaterial = readSceneGrid(x + 1, gridCell.y);
			Hit objectHit = hitObject(origin, dir, shape, positionShape.xyz, scaleMaterial.xyz);
			objectHit.material = int(scaleMaterial.w);
			if (objectHit.distance < hit.distance) hit = objectHit;
		}

		float edgeX = (dir.x > 0.0 ? cell.x + 1 : cell.x) * CELL_SIZE;
		float edgeZ = (dir.z > 0.0 ? cell.y + 1 : cell.y) * CELL_SIZE;
		travelled = min((edgeX - origin.x) / dir.x, (edgeZ - origin.z) / dir.z) + 0.001;
	}

	return hit;
}

vec3 skyGradient(vec3 dir) {
	vec3 sky = mix(horizonColor, zenithColor, smoothstep(0.0, 0.6, dir.y));
	float dusk = max(-dot(dir, moonDirection), 0.0) * exp(-9.0 * abs(dir.y));
	sky = mix(sky, duskColor, 0.6 * dusk);

	float toMoon = max(dot(dir, moonDirection), 0.0);
	float moonGlow = 0.25 * pow(toMoon, 6.0) + 0.6 * pow(toMoon, 300.0);
	return sky + moonGlow * moonColor;
}

float mountainHeight(float angle) {
	float height = 0.22;
	height -= 0.1 * abs(sin(angle * 3.0 + 1.0));
	height -= 0.06 * abs(sin(angle * 8.0));
	height -= 0.03 * abs(sin(angle * 21.0 + 2.0));
	height -= 0.012 * abs(sin(angle * 55.0));
	return height;
}

vec3 aurora(vec3 dir) {
	float angle = atan(dir.z, dir.x);
	float bottomEdge = 0.28 + 0.06 * sin(angle * 3.0 + time * 0.1) + 0.03 * sin(angle * 8.0 - time * 0.15);
	float height = dir.y - bottomEdge;
	if (height < 0.0) return vec3(0.0);

	float rays = 0.6 + 0.4 * sin(angle * 60.0 + 2.0 * sin(angle * 7.0 + time * 0.3));
	float brightness = min(height * 30.0, 1.0) * exp(-6.0 * height) * rays;
	return 0.3 * brightness * mix(auroraGreen, auroraPurple, min(height * 3.0, 1.0));
}

vec3 skyColor(vec3 dir) {
	float starRandom = random(floor(dir * starGrid)) / starChance;
	float star = starRandom < 1.0 ? 1.0 + 0.6 * sin(time * 3.0 + starRandom * 40.0) : 0.0;
	float starFade = smoothstep(0.0, 0.3, dir.y);
	float moon = smoothstep(moonEdge, moonEdge + 0.0002, dot(dir, moonDirection));

	float height = mountainHeight(atan(dir.z, dir.x));
	if (dir.y < height) {
		return mix(skyGradient(dir), mountainColor, 0.8 * max(dir.y, 0.0) / height);
	}

	return skyGradient(dir) + (aurora(dir) + star) * starFade + 3.0 * moon;
}

vec3 pointLights(vec3 p, vec3 n) {
	ivec2 cell = ivec2(floor(p.xz / CELL_SIZE));
	vec3 light = vec3(0.0);

	for (int offsetX = -1; offsetX <= 1; ++offsetX) {
		for (int offsetZ = -1; offsetZ <= 1; ++offsetZ) {
			ivec2 gridCell = (cell + ivec2(offsetX, offsetZ)) & (GRID_SIZE - 1);
			int x = gridCell.x * TEXELS_PER_CELL + LIGHT_TEXEL;
			vec3 toLight = readSceneGrid(x, gridCell.y).xyz - p;
			vec3 lightColor = readSceneGrid(x + 1, gridCell.y).xyz;

			float distance = length(toLight);
			float fade = max(1.0 - distance / lightRadius, 0.0);
			light += lightColor * fade * fade * max(dot(n, toLight / distance), 0.0);
		}
	}

	return light;
}

vec3 shade(vec3 albedo, vec3 p, vec3 n, float shadow) {
	float NdotL = max(dot(n, moonDirection), 0.0);
	vec3 ambient = mix(moonColor * 0.2, vec3(0.09, 0.15, 0.36), 0.5 + 0.5 * n.y);
	vec3 light = moonColor * 0.8 * NdotL * shadow + ambient + pointLights(p, n);

	return albedo * light;
}

vec3 addFog(vec3 color, vec3 toSurface) {
	float fog = smoothstep(0.0, fogDistance, length(toSurface));
	return mix(color, skyGradient(normalize(toSurface)), fog);
}

vec3 surfaceColor(int mat, vec3 p, vec3 n, vec3 position, vec3 scale, float shadow) {
	return shade(getAlbedo(mat, p, n, position, scale), p, n, shadow) + getEmission(mat, p, position, scale);
}

vec3 reflection(vec3 dir) {
	Hit hit = trace(worldPosition, dir);
	if (hit.distance == MISS) return skyColor(dir);

	vec3 p = worldPosition + dir * hit.distance;
	float shadow = trace(p + hit.normal * 0.01, moonDirection).distance == MISS ? 1.0 : 0.2;
	return addFog(surfaceColor(hit.material, p, hit.normal, hit.position, hit.scale, shadow), dir * hit.distance);
}

float softShadow(vec3 n) {
	int visible = 0;

	for (int i = 0; i < SHADOW_RAYS; ++i) {
		vec3 seed = vec3(gl_FragCoord.xy, i);
		vec3 offset = vec3(random(seed), random(seed + 0.3), random(seed + 0.6)) - 0.5;
		vec3 dir = normalize(moonDirection + offset * MOON_SIZE);

		if (trace(worldPosition + n * 0.01, dir).distance == MISS) visible++;
	}

	return float(visible) / SHADOW_RAYS;
}

void main() {
	if (material == SKY) {
		finalColor = skyColor(normalize(worldPosition - cameraPosition));
		return;
	}

	vec3 n = normalize(worldNormal);
	float NdotL = max(dot(n, moonDirection), 0.0);

	vec3 lightCoords = lightPovCoords.xyz / lightPovCoords.w;
	float shadow = 1.0;
	if (NdotL > 0.0 && abs(lightCoords.x) <= 1.0 && abs(lightCoords.y) <= 1.0 && abs(lightCoords.z) <= 1.0) {
		float depth = lightCoords.z * 0.5 + 0.5;
		vec2 depthUV = lightCoords.xy * 0.5 + 0.5;
		float existingDepth = texture(depthMap, depthUV).r;
		shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;
	}

	if (NdotL > 0.0) shadow *= mix(0.2, 1.0, softShadow(n));

	vec3 color = surfaceColor(material, worldPosition, n, objectPosition, objectScale, shadow);

	if (material == ICE) {
		vec3 viewDir = normalize(worldPosition - cameraPosition);
		float fresnel = pow(1.0 - max(dot(-viewDir, n), 0.0), 5.0);
		color = mix(color, reflection(reflect(viewDir, n)), mix(minReflection, 1.0, fresnel));
	}

	finalColor = addFog(color, worldPosition - cameraPosition);
}
