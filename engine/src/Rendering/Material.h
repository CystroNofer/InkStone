#pragma once

#include "Asset/ShaderManager.h"
#include "Rendering/Texture.h"

namespace NXTN {
	using MaterialParamVal = std::variant<
		//bool,
		int,
		unsigned int,
		float,
		//vec2,
		vec3,
		vec4,
		mat4,
		Handle<Texture2D>
	>;

	struct MaterialParam
	{
		ShaderVariableType type;
		MaterialParamVal value;
	};

	class Material
	{
	public:
		Material(Handle<Shader> shaderHandle);
		~Material() {}

		void Bind();
		void Unbind();

		void SetUniformInt(const std::string& name, int i);
		void SetUniformUInt(const std::string& name, unsigned int i);
		void SetUniformFloat(const std::string& name, float f);
		void SetUniformFloat3(const std::string& name, const vec3& f3);
		void SetUniformFloat4(const std::string& name, const vec4& f4);
		void SetUniformMat4(const std::string& name, const mat4& m);
		void SetUniformTex2D(const std::string& name, Handle<Texture2D> texHandle);

		bool TrySetUniformInt(const std::string& name, int i);
		bool TrySetUniformUInt(const std::string& name, unsigned int i);
		bool TrySetUniformFloat(const std::string& name, float f);
		bool TrySetUniformFloat3(const std::string& name, const vec3& f3);
		bool TrySetUniformFloat4(const std::string& name, const vec4& f4);
		bool TrySetUniformMat4(const std::string& name, const mat4& m);
		bool TrySetUniformTex2D(const std::string& name, Handle<Texture2D> texHandle);

		Handle<Shader> GetShaderHandle() const { return m_ShaderHandle; }

	private:
		bool SetParameter(const std::string& name, ShaderVariableType type, MaterialParamVal value, bool reportFailure);

		Handle<Shader> m_ShaderHandle;
		std::unordered_map<std::string, MaterialParam> m_Parameters;
	};
}

