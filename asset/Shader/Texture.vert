REQUIRE
{
	MVP_MATRIX
	// LIGHT
}

INPUT
{
	float3 a_PositionOS;
	float2 a_TexCoord;
}

OUTPUT
{
	float2 v_TexCoord;
}

CODE
{
	void main()
	{
		v_TexCoord = a_TexCoord;

		gl_Position = NXTN_MATRIX_MVP * vec4(a_PositionOS, 1);
	}
}