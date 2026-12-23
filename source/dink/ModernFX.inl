//Lighting, weather, ground detail and free movement for the modern look.  Included by dink.cpp.
//Everything here is generated in code, no image files.  Base game only, off with -classichud.

namespace ModernFX
{
	const float GX = 20, GY = 0, GW = 600, GH = 400; //the playfield in Dink's coordinates
	const int LX = 60, LY = 40;                      //light grid cells
	const float DAY_MS = 14 * 60 * 1000.0f;          //one full day

	static GLuint s_detailTex = 0, s_dotTex = 0;
	static float s_hourBase = 9.5f;
	static bool s_bInit = false;

	struct Light { float x, y, radius, r, g, b; };
	struct Mote { float x, y, vx, vy, life, maxLife, size; int kind; };
	static vector<Light> s_lights;
	static vector<Mote> s_motes;
	static uint32 s_lastTick = 0;
	static float s_moteDebt = 0;

	static float Clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
	static float Mix(float a, float b, float t) { return a + (b - a) * t; }
	static float Rnd() { return (rand() % 10000) / 10000.0f; }

	static float Hash(int x, int y)
	{
		uint32 n = (uint32)x * 374761393u + (uint32)y * 668265263u;
		n = (n ^ (n >> 13)) * 1274126177u;
		return float((n ^ (n >> 16)) & 0xFFFF) / 65535.0f;
	}
	//value noise.  period > 0 makes it tile
	static float Noise(float x, float y, int period = 0)
	{
		int xi = (int)floorf(x), yi = (int)floorf(y);
		float fx = x - xi, fy = y - yi;
		fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
		int x1 = xi + 1, y1 = yi + 1;
		if (period > 0) { xi = ((xi % period) + period) % period; yi = ((yi % period) + period) % period; x1 = ((x1 % period) + period) % period; y1 = ((y1 % period) + period) % period; }
		return Mix(Mix(Hash(xi, yi), Hash(x1, yi), fx), Mix(Hash(xi, y1), Hash(x1, y1), fx), fy);
	}

	static bool On() { return ModernHUD::Enabled() && g_sprite[1].active && g_sprite[1].brain == 1 && GetDinkGameMode() != DINK_GAME_MODE_MOUSE; }
	static bool Indoors() { return g_MapInfo.indoor[SafeMapIndex(*pmap)] != 0; }

	float GetHour()
	{
		if (!s_bInit)
		{
			s_bInit = true;
			vector<string> p = GetBaseApp()->GetCommandLineParms();
			for (size_t i = 0; i + 1 < p.size(); i++) if (p[i] == "-hour") s_hourBase = (float)atof(p[i + 1].c_str());
		}
		return fmodf(s_hourBase + 24.0f * GetBaseApp()->GetGameTick() / DAY_MS, 24.0f);
	}

	//ambient light through the day. 0.5 is "as painted", the blend doubles it
	static void Ambient(float hour, float &r, float &g, float &b)
	{
		static const float k[][4] = {
			{0, .15f,.19f,.34f}, {4.5f, .16f,.20f,.35f}, {6, .44f,.35f,.37f}, {7.5f, .60f,.49f,.38f}, {10, .54f,.53f,.48f},
			{15, .55f,.53f,.46f}, {17.5f, .64f,.47f,.31f}, {19, .47f,.30f,.33f}, {20.5f, .20f,.22f,.37f}, {24, .15f,.19f,.34f} };
		for (int i = 0; i < 9; i++) if (hour <= k[i + 1][0])
		{
			float t = (hour - k[i][0]) / (k[i + 1][0] - k[i][0]);
			r = Mix(k[i][1], k[i + 1][1], t); g = Mix(k[i][2], k[i + 1][2], t); b = Mix(k[i][3], k[i + 1][3], t);
			return;
		}
	}

	static float Night(float hour) { return hour < 12 ? Clamp01((7.0f - hour) / 1.5f) : Clamp01((hour - 18.5f) / 1.5f); }

	static void Upload(GLuint &tex, const vector<uint8> &px, int size, bool bRepeat)
	{
		glGenTextures(1, &tex);
		glBindTexture(GL_TEXTURE_2D, tex);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, &px[0]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, bRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, bRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
	}

	static void EnsureTextures()
	{
		if (s_detailTex != 0 && glIsTexture(s_detailTex)) return; //the driver can drop them when the window changes
		const int S = 512;
		vector<uint8> px(S * S * 4);
		vector<float> h(S * S);
		for (int y = 0; y < S; y++) for (int x = 0; x < S; x++)
			h[y * S + x] = Noise(x / 2.0f, y / 4.0f, 0 + 128) * 0.55f + Noise(x / 8.0f, y / 8.0f, 64) * 0.3f + Noise(x / 32.0f, y / 32.0f, 16) * 0.5f;
		for (int y = 0; y < S; y++) for (int x = 0; x < S; x++)
		{
			//light the height map from the upper left so it reads as relief, not static
			float d = h[y * S + x] - h[((y + 1) % S) * S + (x + 1) % S];
			float v = 0.5f + d * 0.42f + (h[y * S + x] - 0.67f) * 0.20f;
			uint8 c = (uint8)(255 * Clamp01(v));
			px[(y * S + x) * 4] = px[(y * S + x) * 4 + 1] = px[(y * S + x) * 4 + 2] = c; px[(y * S + x) * 4 + 3] = 255;
		}
		Upload(s_detailTex, px, S, true);

		const int D = 64;
		px.assign(D * D * 4, 0);
		for (int y = 0; y < D; y++) for (int x = 0; x < D; x++)
		{
			float dx = (x - 31.5f) / 31.5f, dy = (y - 31.5f) / 31.5f;
			float v = Clamp01(1 - sqrtf(dx * dx + dy * dy)); v = v * v;
			uint8 c = (uint8)(255 * v);
			for (int i = 0; i < 4; i++) px[(y * D + x) * 4 + i] = c;
		}
		Upload(s_dotTex, px, D, false);
	}

	static void Begin(bool bTexture, GLenum src, GLenum dst)
	{
		g_globalBatcher.Flush();
		SetupOrtho();
		glEnable(GL_BLEND);
		glBlendFunc(src, dst);
		glDisable(GL_ALPHA_TEST);
		if (bTexture) { glEnable(GL_TEXTURE_2D); glEnableClientState(GL_TEXTURE_COORD_ARRAY); }
		else { glDisable(GL_TEXTURE_2D); glDisableClientState(GL_TEXTURE_COORD_ARRAY); }
		glEnableClientState(GL_VERTEX_ARRAY);
	}

	static void End()
	{
		glDisableClientState(GL_COLOR_ARRAY);
		glColor4f(1, 1, 1, 1);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDisable(GL_BLEND);
		glEnable(GL_TEXTURE_2D);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glBindTexture(GL_TEXTURE_2D, 0);
		g_lastBound = 0;
	}

	static void Quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1)
	{
		GLfloat vt[] = { x,y, x + w,y, x + w,y + h, x,y + h };
		GLfloat uv[] = { u0,v0, u1,v0, u1,v1, u0,v1 };
		glVertexPointer(2, GL_FLOAT, 0, vt);
		glTexCoordPointer(2, GL_FLOAT, 0, uv);
		glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
	}

	//call after the ground is drawn and before the sprites
	void DrawGroundDetail()
	{
		if (!On()) return;
		EnsureTextures();
		Begin(true, GL_DST_COLOR, GL_SRC_COLOR);
		glBindTexture(GL_TEXTURE_2D, s_detailTex);
		//the pattern continues across screens
		float ox = float(((*pmap - 1) % 32) * 600) / 150.0f, oy = float(((*pmap - 1) / 32) * 400) / 150.0f;
		ox -= floorf(ox); oy -= floorf(oy);
		Quad(GX, GY, GW, GH, ox, oy, ox + GW / 150.0f, oy + GH / 150.0f);
		End();
	}

	static void CollectLights(uint32 now, float night)
	{
		s_lights.clear();
		for (int i = 2; i <= g_dglos.last_sprite_created && i < C_MAX_SPRITES_AT_ONCE; i++)
		{
			if (!g_sprite[i].active) continue;
			int seq = g_sprite[i].seq ? g_sprite[i].seq : g_sprite[i].pseq;
			float flick = 0.86f + 0.14f * Noise(now / 90.0f, i * 7.3f) + 0.10f * (Noise(now / 260.0f, i * 3.1f) - 0.5f);
			float x = (float)g_sprite[i].x, y = (float)g_sprite[i].y - 22;
			if (seq == 86) { Light l = { x, y + 14, 330 * (0.95f + 0.05f * flick), .95f * flick, .52f * flick, .20f * flick }; s_lights.push_back(l); }
			else if (seq == 425 || (seq >= 155 && seq <= 157) || seq == 20) { Light l = { x, y, 210, .80f * flick, .44f * flick, .16f * flick }; s_lights.push_back(l); }
			else if (seq == 427) { Light l = { x, y, 150, .90f * flick, .46f * flick, .14f * flick }; s_lights.push_back(l); }
		}
		//you can always see your own feet at night
		float self = Indoors() ? 0.10f : 0.30f * night;
		if (self > 0) { Light l = { (float)g_sprite[1].x, (float)g_sprite[1].y - 20, 130, self * 0.95f, self * 0.85f, self * 0.65f }; s_lights.push_back(l); }
	}

	static void DrawLightmap(uint32 now, float hour, float night, bool bIn)
	{
		static GLfloat vt[(LX + 1) * (LY + 1) * 2];
		static GLfloat col[(LX + 1) * (LY + 1) * 4];
		static GLushort idx[LX * LY * 6];
		float ar, ag, ab;
		if (bIn) { ar = .27f; ag = .25f; ab = .31f; } else Ambient(hour, ar, ag, ab);
		float wx = float(((*pmap - 1) % 32) * 600), wy = float(((*pmap - 1) / 32) * 400);
		float t = now / 1000.0f;

		for (int y = 0; y <= LY; y++) for (int x = 0; x <= LX; x++)
		{
			int n = y * (LX + 1) + x;
			float px = GX + GW * x / LX, py = GY + GH * y / LY;
			float r = ar, g = ag, b = ab;
			if (!bIn)
			{
				//big slow cloud shadows, and quick ripples of wind over the grass
				float c = Noise((wx + px - t * 16) / 260.0f, (wy + py - t * 6) / 200.0f) * 0.7f + Noise((wx + px - t * 20) / 110.0f, (wy + py) / 90.0f) * 0.3f;
				float s = 1.0f - 0.34f * Clamp01((c - 0.48f) * 4.0f) * (1 - night * 0.6f);
				float w = 1.0f + 0.07f * (Noise((wx + px - t * 95) / 70.0f, (wy + py - t * 25) / 26.0f) - 0.5f);
				r *= s * w; g *= s * w; b *= Mix(1.0f, s, 0.75f) * w;
			}
			for (size_t i = 0; i < s_lights.size(); i++)
			{
				const Light &l = s_lights[i];
				float dx = px - l.x, dy = (py - l.y) * 1.25f;
				float d = 1 - sqrtf(dx * dx + dy * dy) / l.radius;
				if (d <= 0) continue;
				d = d * d * (3 - 2 * d);
				r += l.r * d; g += l.g * d; b += l.b * d;
			}
			//edges fall off a little so the eye stays in the middle
			float ex = (px - GX) / GW * 2 - 1, ey = (py - GY) / GH * 2 - 1;
			float v = 1 - 0.20f * Clamp01((ex * ex + ey * ey) - 0.55f);
			vt[n * 2] = px; vt[n * 2 + 1] = py;
			col[n * 4] = Clamp01(r * v); col[n * 4 + 1] = Clamp01(g * v); col[n * 4 + 2] = Clamp01(b * v); col[n * 4 + 3] = 1;
		}
		int k = 0;
		for (int y = 0; y < LY; y++) for (int x = 0; x < LX; x++)
		{
			GLushort a = (GLushort)(y * (LX + 1) + x), c = (GLushort)(a + LX + 1);
			idx[k++] = a; idx[k++] = a + 1; idx[k++] = c; idx[k++] = c; idx[k++] = a + 1; idx[k++] = c + 1;
		}
		Begin(false, GL_DST_COLOR, GL_SRC_COLOR);
		glEnableClientState(GL_COLOR_ARRAY);
		glVertexPointer(2, GL_FLOAT, 0, vt);
		glColorPointer(4, GL_FLOAT, 0, col);
		glDrawElements(GL_TRIANGLES, k, GL_UNSIGNED_SHORT, idx);
		End();
	}

	static void Dot(float x, float y, float radius, float r, float g, float b, float a)
	{
		glColor4f(r * a, g * a, b * a, 1);
		Quad(x - radius, y - radius, radius * 2, radius * 2, 0, 0, 1, 1);
	}

	static void DrawParticles(uint32 now, float night, bool bIn, float dt)
	{
		//kinds: 0 dust or pollen, 1 ember, 2 firefly
		static int s_map = -1;
		if (s_map != *pmap) { s_map = *pmap; s_motes.clear(); }
		s_moteDebt += dt * (bIn ? 14.0f : 9.0f);
		while (s_moteDebt > 1)
		{
			s_moteDebt -= 1;
			if (s_motes.size() > 90) continue;
			Mote m; m.life = 0;
			if (bIn && !s_lights.empty() && s_lights[0].radius > 140 && Rnd() < 0.7f)
			{
				m.kind = 1; m.x = s_lights[0].x + (Rnd() - .5f) * 26; m.y = s_lights[0].y + 6;
				m.vx = (Rnd() - .5f) * 14; m.vy = -18 - Rnd() * 26; m.maxLife = 1.0f + Rnd() * 1.4f; m.size = 1.4f + Rnd() * 1.4f;
			}
			else
			{
				m.kind = (!bIn && night > 0.5f) ? 2 : 0;
				m.x = GX + Rnd() * GW; m.y = GY + Rnd() * GH;
				m.vx = bIn ? (Rnd() - .5f) * 6 : (m.kind == 2 ? (Rnd() - .5f) * 16 : 14 + Rnd() * 18); m.vy = (Rnd() - .5f) * 8;
				m.maxLife = 4 + Rnd() * 4; m.size = m.kind == 2 ? 5.0f : 1.3f + Rnd() * 1.3f;
			}
			s_motes.push_back(m);
		}

		Begin(true, GL_ONE, GL_ONE);
		glBindTexture(GL_TEXTURE_2D, s_dotTex);
		for (size_t i = 0; i < s_lights.size(); i++)
		{
			const Light &l = s_lights[i];
			if (l.r < 0.4f) continue;
			Dot(l.x, l.y, l.radius * 0.42f, l.r, l.g * 0.85f, l.b * 0.7f, 0.30f); //the bloom around a flame
		}
		for (size_t i = 0; i < s_motes.size();)
		{
			Mote &m = s_motes[i];
			m.life += dt;
			if (m.life >= m.maxLife) { m = s_motes.back(); s_motes.pop_back(); continue; }
			float sway = sinf(now / 700.0f + i * 1.7f) * 6;
			m.x += (m.vx + sway) * dt; m.y += m.vy * dt;
			float a = sinf(3.14159f * m.life / m.maxLife);
			if (m.x > GX + 4 && m.x < GX + GW - 4 && m.y > GY + 4 && m.y < GY + GH - 4)
			{
				if (m.kind == 1) Dot(m.x, m.y, m.size * 1.6f, 1, .55f, .18f, a);
				else if (m.kind == 2) Dot(m.x, m.y, m.size, .75f, 1, .35f, a * (0.35f + 0.65f * Clamp01(sinf(now / 420.0f + i * 2.3f))));
				else Dot(m.x, m.y, m.size, 1, .95f, .75f, a * 0.45f);
			}
			i++;
		}
		End();
	}

	//call after the sprites, before text and the HUD
	void DrawLighting()
	{
		if (!On()) return;
		EnsureTextures();
		uint32 now = GetBaseApp()->GetGameTick();
		float dt = rt_min(0.1f, (now - s_lastTick) / 1000.0f);
		s_lastTick = now;
		bool bIn = Indoors();
		float hour = GetHour(), night = Night(hour);
		CollectLights(now, night);
		DrawLightmap(now, hour, night, bIn);
		if (!g_bTransitionActive) DrawParticles(now, night, bIn, dt);
	}

	//----------------------------------------------------------------------------------------------
	//Movement.  Speeds up, slows down and curves instead of snapping, and slides along walls and
	//around corners.  Doors, warps and things you can push still go through the original checks.

	static float s_vx = 0, s_vy = 0, s_remX = 0, s_remY = 0;

	static int HardAt(int x, int y) { return get_hard(1, x - 20, y); }
	static bool IsSpecial(int hard) { return hard > 100 && hard - 100 < 100 && g_dglos.g_smallMap.sprite[hard - 100].prop != 0; }

	void StopMoving() { s_vx = s_vy = s_remX = s_remY = 0; }

	//returns true if it handled this frame's walking
	bool Walk(int h)
	{
		if (h != 1 || !ModernHUD::Enabled()) return false;

		float ix = (sjoy.right ? 1.0f : 0) - (sjoy.left ? 1.0f : 0);
		float iy = (sjoy.down ? 1.0f : 0) - (sjoy.up ? 1.0f : 0);
		bool bInput = ix != 0 || iy != 0;
		if (ix != 0 && iy != 0) { ix *= 0.7071f; iy *= 0.7071f; }

		float speed = (float)g_sprite[h].speed;
		float grip = bInput ? 0.24f : 0.34f;
		s_vx += (ix * speed - s_vx) * grip;
		s_vy += (iy * speed - s_vy) * grip;
		if (!bInput && fabsf(s_vx) + fabsf(s_vy) < 0.25f) { StopMoving(); return true; }

		if (bInput)
		{
			static const int dirs[3][3] = { {7,8,9}, {4,5,6}, {1,2,3} };
			int dir = dirs[iy < 0 ? 0 : (iy > 0 ? 2 : 1)][ix < 0 ? 0 : (ix > 0 ? 2 : 1)];
			changedir(dir, h, g_sprite[h].base_walk);
		}

		s_remX += s_vx; s_remY += s_vy;
		int mx = (int)s_remX, my = (int)s_remY;
		s_remX -= mx; s_remY -= my;
		int steps = rt_max(abs(mx), abs(my));
		if (steps > 20) steps = 20;
		int doneX = 0, doneY = 0;

		for (int i = 1; i <= steps; i++)
		{
			int sx = mx * i / steps - doneX, sy = my * i / steps - doneY;
			doneX += sx; doneY += sy;
			int x = g_sprite[h].x, y = g_sprite[h].y;
			int hard = HardAt(x + sx, y + sy);
			if (hard != 0 && !IsSpecial(hard) && !GetApp()->GetGhostMode())
			{
				if (sx != 0 && sy != 0)
				{
					if (HardAt(x + sx, y) == 0) { sy = 0; s_vy *= 0.6f; hard = 0; }
					else if (HardAt(x, y + sy) == 0) { sx = 0; s_vx *= 0.6f; hard = 0; }
				}
				else
				{
					//only just clipping a corner: ease around it
					for (int n = 1; n <= 7 && hard != 0; n++) for (int s = -1; s <= 1; s += 2)
					{
						int ox = sy != 0 ? s : 0, oy = sx != 0 ? s : 0;
						if (HardAt(x + sx + ox * n, y + sy + oy * n) == 0 && HardAt(x + ox, y + oy) == 0) { sx = ox; sy = oy; hard = 0; break; }
					}
				}
			}
			g_sprite[h].x = x + sx; g_sprite[h].y = y + sy;
			g_sprite[h].moveman++;
			g_sprite[h].lpx[g_sprite[h].moveman] = g_sprite[h].x;
			g_sprite[h].lpy[g_sprite[h].moveman] = g_sprite[h].y;
			if (hard != 0) { StopMoving(); break; } //the original check runs next, and handles doors and pushing
		}
		return true;
	}
}
