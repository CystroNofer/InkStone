INPUT
{
	float2 v_TexCoord;
}

UNIFORM
{
	Tex2D u_MainTex;
}

OUTPUT
{
	Color color;
}

CODE
{
	void main()
	{
		color = texture(u_MainTex, v_TexCoord);
	}
}