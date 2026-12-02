#pragma once

#include "ECS/Component.h"
#include "Math/Math.h"

namespace NXTN {
	enum class LightType { Point, Directional };

	class BaseLightComponent : public ECSComponent {
	public:
		virtual ~BaseLightComponent() = default;
		inline virtual LightType GetLightType() const = 0;

		float intensity = 1.0f;
		vec3 color = vec3(1.0f);

	protected:
		BaseLightComponent() = default;
	};
}