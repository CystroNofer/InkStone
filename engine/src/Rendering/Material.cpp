#include "pch.h"

#include "Material.h"

#include "Asset/TextureManager.h"

namespace NXTN {
	Material::Material(Handle<Shader> shaderHandle)
		: m_ShaderHandle(shaderHandle)
	{
		for (const ShaderVariableDescriptor& uniform : ShaderManager::Get(shaderHandle)->GetUniformList())
		{
			switch (uniform.type)
			{
			case ShaderVariableType::Int:
				m_Parameters[uniform.name] = { uniform.type, 0 };
				break;
			case ShaderVariableType::UInt:
				m_Parameters[uniform.name] = { uniform.type, 0u };
				break;
			case ShaderVariableType::Float:
				m_Parameters[uniform.name] = { uniform.type, 0.0f };
				break;
			case ShaderVariableType::Float3:
				m_Parameters[uniform.name] = { uniform.type, vec3(0.0f) };
				break;
			case ShaderVariableType::Float4:
				m_Parameters[uniform.name] = { uniform.type, vec4(0.0f) };
				break;
			case ShaderVariableType::Mat4:
				m_Parameters[uniform.name] = { uniform.type, mat4(1.0f) };
				break;
			case ShaderVariableType::Tex2D:
				m_Parameters[uniform.name] = { uniform.type, Handle<Texture2D>() };
				break;
			default:
				Log::Warning("Unsupported uniform type for material: %s", uniform.name.c_str());
				break;
			}
			//std::cout << "Material uniform: " << uniform.name << ", type: " << static_cast<int>(uniform.type) << std::endl;
		}
	}

	void Material::Bind()
	{
		Shader* shader = ShaderManager::Get(m_ShaderHandle);
		if (!shader)
		{
			Log::Warning("Material shader is invalid.");
			return;
		}
		shader->Bind();

		unsigned int textureSlot = 0;

		for (const auto& [name, param] : m_Parameters)
		{
			switch (param.type)
			{
			case ShaderVariableType::Int:
				shader->SetUniformInt(name, std::get<int>(param.value));
				break;
			case ShaderVariableType::UInt:
				shader->SetUniformUInt(name, std::get<unsigned int>(param.value));
				break;
			case ShaderVariableType::Float:
				shader->SetUniformFloat(name, std::get<float>(param.value));
				break;
			case ShaderVariableType::Float3:
				shader->SetUniformFloat3(name, std::get<vec3>(param.value).x, std::get<vec3>(param.value).y, std::get<vec3>(param.value).z);
				break;
			case ShaderVariableType::Float4:
				shader->SetUniformFloat4(name, std::get<vec4>(param.value).x, std::get<vec4>(param.value).y, std::get<vec4>(param.value).z, std::get<vec4>(param.value).w);
				break;
			case ShaderVariableType::Mat4:
				shader->SetUniformMat4(name, std::get<mat4>(param.value));
				break;
			case ShaderVariableType::Tex2D:
			{
				Texture2D* texPtr = TextureManager::Get(std::get<Handle<Texture2D>>(param.value));
				if (texPtr == nullptr)
				{
					Log::Warning("Material texture is invalid: %s", name.c_str());
					break;
				}
				texPtr->Bind(textureSlot);
				shader->SetUniformTex2D(name, textureSlot);
				textureSlot++;
				break;
			}
			default:
				Log::Warning("Unsupported uniform type for material: %s", name.c_str());
				break;
			}
		}
	}

	void Material::Unbind()
	{
		Shader* shader = ShaderManager::Get(m_ShaderHandle);
		if (!shader)
		{
			Log::Warning("Material shader is invalid.");
			return;
		}
		shader->Unbind();
	}

	bool Material::SetParameter(const std::string& name, ShaderVariableType type, MaterialParamVal value, bool reportFailure)
	{
		std::unordered_map<std::string, MaterialParam>::iterator entry = m_Parameters.find(name);
		if (entry == m_Parameters.end())
		{
			if (reportFailure)
				Log::Warning("Uniform name %s not found in material.", name.c_str());
			return false;
		}
		if (entry->second.type != type)
		{
			if (reportFailure)
				Log::Warning("Uniform %s type mismatch.", name.c_str());
			return false;
		}
		//if (ShaderManager::Get(m_ShaderHandle) == nullptr)
		//{
		//	if (reportFailure)
		//		Log::Warning("Material shader is invalid.");
		//	return false;
		//}
		entry->second.value = std::move(value);
		return true;
	}

	bool Material::TrySetUniformInt(const std::string& name, int i)
	{
		return SetParameter(name, ShaderVariableType::Int, i, false);
	}

	bool Material::TrySetUniformUInt(const std::string& name, unsigned int i)
	{
		return SetParameter(name, ShaderVariableType::UInt, i, false);
	}

	bool Material::TrySetUniformFloat(const std::string& name, float f)
	{
		return SetParameter(name, ShaderVariableType::Float, f, false);
	}

	bool Material::TrySetUniformFloat3(const std::string& name, const vec3& f3)
	{
		return SetParameter(name, ShaderVariableType::Float3, f3, false);
	}

	bool Material::TrySetUniformFloat4(const std::string& name, const vec4& f4)
	{
		return SetParameter(name, ShaderVariableType::Float4, f4, false);
	}

	bool Material::TrySetUniformMat4(const std::string& name, const mat4& m)
	{
		return SetParameter(name, ShaderVariableType::Mat4, m, false);
	}

	bool Material::TrySetUniformTex2D(const std::string& name, Handle<Texture2D> texHandle)
	{
		return SetParameter(name, ShaderVariableType::Tex2D, texHandle, false);
	}

	void Material::SetUniformInt(const std::string& name, int i)
	{
		SetParameter(name, ShaderVariableType::Int, i, true);
	}

	void Material::SetUniformUInt(const std::string& name, unsigned int i)
	{
		SetParameter(name, ShaderVariableType::UInt, i, true);
	}

	void Material::SetUniformFloat(const std::string& name, float f)
	{
		SetParameter(name, ShaderVariableType::Float, f, true);
	}

	void Material::SetUniformFloat3(const std::string& name, const vec3& f3)
	{
		SetParameter(name, ShaderVariableType::Float3, f3, true);
	}

	void Material::SetUniformFloat4(const std::string& name, const vec4& f4)
	{
		SetParameter(name, ShaderVariableType::Float4, f4, true);
	}

	void Material::SetUniformMat4(const std::string& name, const mat4& m)
	{
		SetParameter(name, ShaderVariableType::Mat4, m, true);
	}

	void Material::SetUniformTex2D(const std::string& name, Handle<Texture2D> texHandle)
	{
		SetParameter(name, ShaderVariableType::Tex2D, texHandle, true);
	}
}
