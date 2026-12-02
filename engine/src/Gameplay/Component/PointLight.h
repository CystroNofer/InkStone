#pragma once

#include "Light.h"

#include <algorithm>

namespace NXTN {
	class PointLight final : public BaseLightComponent {
	public:
		PointLight(float intensity, vec3 color, float range)
			: BaseLightComponent(), range(range)
		{
			this->intensity = std::max(0.0f, intensity);
			this->color = vec3(
				std::clamp(color.x, 0.0f, 1.0f),
				std::clamp(color.y, 0.0f, 1.0f),
				std::clamp(color.z, 0.0f, 1.0f)
			);
		}

		inline LightType GetLightType() const override { return LightType::Point; }

		float range = 10.0f;
	};
}
