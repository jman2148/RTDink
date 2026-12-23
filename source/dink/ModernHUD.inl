//Modern in-game HUD.  Included by dink.cpp, uses its player stat pointers directly.
//Replaces the stone frame with an overlay on the full width view.  Base game only: DMODs can ship their
//own status art, so they keep the classic bar.  Run with -classichud to get the old look back.

namespace ModernHUD
{
	const uint32 SHOW_MS = 5000;
	const uint32 FADE_MS = 700;

	struct Tracked
	{
		int last; uint32 changedAt;
		void Update(int v, uint32 now) { if (v != last) { last = v; changedAt = now; } }
		float Alpha(uint32 now) const
		{
			uint32 t = now - changedAt;
			if (t < SHOW_MS) return 1.0f;
			if (t > SHOW_MS + FADE_MS) return 0.0f;
			return 1.0f - float(t - SHOW_MS) / FADE_MS;
		}
	};

	static Tracked s_life = {-1,0}, s_exp = {-1,0}, s_gold = {-1,0}, s_goal = {-1,0};
	static float s_lifeTrail = 0;
	static uint32 s_lastTick = 0;
	static int s_promptSprite = 0;
	static uint32 s_promptCheckedAt = 0;

	static uint32 Col(int r, int g, int b, float a) { return MAKE_RGBA(r, g, b, (int)(255 * rt_max(0.0f, rt_min(1.0f, a)))); }

	//the engine asserts on fully transparent fills
	static void Fill(float x, float y, float w, float h, uint32 color)
	{
		if (GET_ALPHA(color) == 0 || w <= 0 || h <= 0) return;
		DrawFilledRect(x, y, w, h, color);
	}

	bool Enabled()
	{
		static int s_classic = -1;
		if (s_classic == -1)
		{
			s_classic = GetApp()->DoesCommandLineParmExist("-classichud") ? 1 : 0;
			LogMsg("HUD: %s", s_classic ? "classic" : "modern");
		}
		return !s_classic && g_dglo.m_dmodGamePathWithDir.empty();
	}

	static bool ShouldDraw()
	{
		return Enabled() && IsDrawingDinkStatusBar() && GetDinkGameMode() == DINK_GAME_MODE_NORMAL
			&& GetDinkSubGameMode() != DINK_SUB_GAME_MODE_SHOWING_BMP && g_sprite[1].active;
	}

	//call before the frame is built, so the switch never happens halfway through one
	void UpdateView()
	{
		if (!Enabled() || g_bTransitionActive || GetDinkGameMode() != DINK_GAME_MODE_NORMAL || g_sprite[1].brain != 1) return;
		if (g_dglo.m_viewOverride == DinkGlobals::VIEW_NONE && g_dglo.m_curView == DinkGlobals::VIEW_FULL)
			g_dglo.SetView(DinkGlobals::VIEW_ZOOMED);
	}

	static int GetVarByName(const char *name)
	{
		for (int i = 1; i < max_vars; i++)
			if (g_dglos.g_playerInfo.var[i].active && compare((char*)name, g_dglos.g_playerInfo.var[i].name)) return g_dglos.g_playerInfo.var[i].var;
		return 0;
	}

	//like locate(), but only looks: locate() also resets the script and its sprite's movement
	static bool ScriptHasTalk(int script)
	{
		if (IsBadScriptIndex(script) || g_scriptInstance[script] == NULL) return false;
		int saved = g_scriptInstance[script]->current;
		g_scriptInstance[script]->current = 0;
		char line[512], w1[100], w2[100], proc[100];
		bool bFound = false;
		while (!bFound && read_next_line(script, line, sizeof(line)))
		{
			strip_beginning_spaces(line);
			w1[0] = w2[0] = proc[0] = 0;
			get_word(line, 1, w1, sizeof(w1));
			if (!compare(w1, (char*)"VOID")) continue;
			get_word(line, 2, w2, sizeof(w2));
			separate_string(w2, 1, '(', proc, sizeof(proc));
			bFound = compare(proc, (char*)"TALK");
		}
		g_scriptInstance[script]->current = saved;
		return bFound;
	}

	//same reach rules as run_through_tag_list_talk()
	static int FindTalkTarget()
	{
		for (int i = 2; i <= g_dglos.last_sprite_created; i++)
		{
			if (!g_sprite[i].active || g_sprite[i].brain == 8 || g_sprite[i].script <= 0) continue;
			rtRect32 box = g_dglos.g_picInfo[getpic(i)].hardbox;
			OffsetRect(&box, g_sprite[i].x, g_sprite[i].y);
			InflateRect(&box, 10, 10);
			switch (g_sprite[1].dir)
			{
			case 6: box.left -= 50; break;
			case 4: box.right += 50; break;
			case 2: box.top -= 35; break;
			case 8: box.bottom += 35; break;
			}
			if (inside_box(g_sprite[1].x, g_sprite[1].y, box) && ScriptHasTalk(g_sprite[i].script)) return i;
		}
		return 0;
	}

	//a plate with its corners cut at 45 degrees
	static void Plate(float x, float y, float w, float h, float cut, uint32 color)
	{
		const float step = 0.5f;
		for (float i = 0; i < cut; i += step)
		{
			float in = cut - i;
			Fill(x + in, y + i, w - in * 2, step, color);
			Fill(x + in, y + h - i - step, w - in * 2, step, color);
		}
		Fill(x, y + cut, w, h - cut * 2, color);
	}

	static void FramedPlate(float x, float y, float w, float h, float cut, float a)
	{
		Plate(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, cut + 0.6f, Col(196, 154, 84, a * 0.9f));
		Plate(x, y, w, h, cut, Col(22, 17, 18, a));
	}

	static float TextW(const string &t, float s) { return GetApp()->GetFont(FONT_SMALL)->MeasureText(t, g_dglo.m_fontSize * s).x; }
	static float TextH(const string &t, float s) { return GetApp()->GetFont(FONT_SMALL)->MeasureText(t, g_dglo.m_fontSize * s).y; }

	static void Text(float x, float y, const string &t, float s, uint32 color, float a)
	{
		RTFont *f = GetApp()->GetFont(FONT_SMALL);
		f->DrawScaled(x + 0.9f, y + 0.9f, t, g_dglo.m_fontSize * s, Col(0, 0, 0, a * 0.85f));
		f->DrawScaled(x, y, t, g_dglo.m_fontSize * s, color);
		g_globalBatcher.Flush();
	}

	static void Bar(float x, float y, float w, float h, float pct, float trail, int r, int g, int b, float a)
	{
		pct = rt_max(0.0f, rt_min(1.0f, pct)); trail = rt_max(pct, rt_min(1.0f, trail));
		FramedPlate(x, y, w, h, h * 0.3f, a);
		float ix = x + 1.5f, iy = y + 1.5f, iw = w - 3, ih = h - 3;
		if (trail > pct) Fill(ix + iw * pct, iy, iw * (trail - pct), ih, Col(240, 214, 160, a));
		Fill(ix, iy, iw * pct, ih, Col(r, g, b, a));
		Fill(ix, iy, iw * pct, ih * 0.35f, Col(255, 255, 255, a * 0.22f));
	}

	static void Icon(float x, float y, float w, float h, int seq, int frame, float a)
	{
		if (!check_seq_status(seq, frame)) return;
		int pic = g_dglos.g_seq[seq].frame[frame];
		if (!g_pSpriteSurface[pic]) return;
		rtRect32 b = g_dglos.g_picInfo[pic].box;
		lpDDSBack->BltFast((int)(x + (w - b.GetWidth()) / 2), (int)(y + (h - b.GetHeight()) / 2), g_pSpriteSurface[pic], &b, DDBLTFAST_SRCCOLORKEY);
		g_globalBatcher.Flush();
	}

	static void KeyTag(float x, float y, const string &key, float a)
	{
		float w = TextW(key, 0.62f) + 8;
		Plate(x, y, w, 11, 2.5f, Col(232, 214, 176, a));
		GetApp()->GetFont(FONT_SMALL)->DrawScaled(x + 4, y + (11 - TextH(key, 0.62f)) / 2, key, g_dglo.m_fontSize * 0.62f, Col(34, 24, 20, a));
		g_globalBatcher.Flush();
	}

	static string GetGoal(string &hint)
	{
		int story = GetVarByName("&story");
		int pig = GetVarByName("&pig_story");
		int duck = GetVarByName("&old_womans_duck");
		if (story == 1 && pig == 0) { hint = "Get the feed sack, then find the pen"; return "Feed the pigs"; }
		if (story == 1 && duck < 3) { hint = "Talk to your neighbors"; return "See who needs a hand"; }
		if (story == 1) { hint = "She has another job for you"; return "Go home to Mother"; }
		if (story == 2) { hint = "Search the woods"; return "Find some AlkTree nuts"; }
		hint = ""; return "";
	}

	void Draw()
	{
		if (!ShouldDraw() || g_dglo.GetActiveView() != DinkGlobals::VIEW_ZOOMED) return;
		if (g_dglos.g_talkInfo.active) return; //conversation choices get the screen to themselves

		uint32 now = GetTick();
		float dt = rt_min(100.0f, float(now - s_lastTick)) / 1000.0f;
		s_lastTick = now;

		int lifeMax = rt_max(1, (int)*plifemax);
		float life = float(*plife) / lifeMax;
		s_life.Update(*plife * 1000 + lifeMax, now);
		s_exp.Update(*pexper, now);
		s_gold.Update(*pgold, now);
		if (s_lifeTrail > life) s_lifeTrail = rt_max(life, s_lifeTrail - dt * 0.5f); else s_lifeTrail = life;

		const float L = 32, T = 12, R = 608, B = 388;

		//danger: the screen edges pulse when one more fight could finish you
		if (life <= 0.3f && *plife > 0)
		{
			float p = 0.10f + 0.10f * (float)SinToZeroToOneRange(SinGamePulseByMS(900));
			for (int i = 0; i < 6; i++)
			{
				float d = 4.0f * (i + 1);
				Fill(20, 0, d, 400, Col(170, 14, 10, p)); Fill(620 - d, 0, d, 400, Col(170, 14, 10, p));
				Fill(20, 0, 600, d, Col(170, 14, 10, p)); Fill(20, 400 - d, 600, d, Col(170, 14, 10, p));
			}
		}

		float a = rt_max(s_life.Alpha(now), s_exp.Alpha(now));
		if (life < 1.0f) a = 1.0f;
		if (a > 0)
		{
			FramedPlate(L, T, 27, 27, 7, a);
			string lv = toString(*plevel);
			Text(L + (27 - TextW(lv, 1.15f)) / 2, T + (27 - TextH(lv, 1.15f)) / 2, lv, 1.15f, Col(244, 222, 170, a), a);
			float w = rt_min(210.0f, 120.0f + lifeMax);
			Bar(L + 33, T + 1, w, 14, life, s_lifeTrail, 190, 44, 36, a);
			string n = toString(*plife) + " / " + toString(lifeMax);
			Text(L + 33 + (w - TextW(n, 0.66f)) / 2, T + 1 + (14 - TextH(n, 0.66f)) / 2, n, 0.66f, Col(255, 246, 228, a), a);
			Bar(L + 33, T + 20, w * 0.75f, 6, float(*pexper) / rt_max(1, next_raise()), 0, 88, 150, 172, a);
		}

		string hint, goal = GetGoal(hint);
		s_goal.Update(goal.empty() ? 0 : (int)HashString(goal.c_str(), (int)goal.length()), now);
		if (!goal.empty())
		{
			float ga = 0.6f + 0.4f * s_goal.Alpha(now);
			float w = rt_max(TextW(goal, 0.9f), TextW(hint, 0.72f)) + 22;
			Plate(R - w, T, w, 30, 5, Col(22, 17, 18, 0.62f * ga));
			Fill(R - w + 6, T + 6, 2, 18, Col(196, 154, 84, ga));
			Text(R - w + 13, T + 4, goal, 0.9f, Col(244, 222, 170, ga), ga);
			Text(R - w + 13, T + 18, hint, 0.72f, Col(214, 206, 196, ga), ga);
		}

		//coins
		float ca = s_gold.Alpha(now);
		if (ca > 0)
		{
			string g = toString(*pgold);
			float w = TextW(g, 0.95f) + 28;
			FramedPlate(L, B - 20, w, 20, 5, ca);
			Plate(L + 7, B - 15, 10, 10, 3.5f, Col(150, 104, 30, ca));
			Plate(L + 8, B - 14, 8, 8, 2.8f, Col(238, 192, 84, ca));
			Text(L + 21, B - 20 + (20 - TextH(g, 0.95f)) / 2, g, 0.95f, Col(255, 240, 206, ca), ca);
		}

		//what's in your hands
		const float SW = 68, SH = 56;
		float x = R - SW;
		if (*pcur_weapon != 0 && g_dglos.g_playerInfo.g_itemData[SafeItemIndex(*pcur_weapon)].active)
		{
			FramedPlate(x, B - SH, SW, SH, 6, 1);
			Icon(x, B - SH, SW, SH, g_dglos.g_playerInfo.g_itemData[SafeItemIndex(*pcur_weapon)].seq, g_dglos.g_playerInfo.g_itemData[SafeItemIndex(*pcur_weapon)].frame, 1);
			KeyTag(x + 5, B - 7, "Ctrl", 1);
			x -= SW + 9;
		}
		if (*pcur_magic != 0 && g_dglos.g_playerInfo.g_MagicData[SafeMagicIndex(*pcur_magic)].active)
		{
			FramedPlate(x, B - SH, SW, SH, 6, 1);
			Icon(x, B - SH, SW, SH, g_dglos.g_playerInfo.g_MagicData[SafeMagicIndex(*pcur_magic)].seq, g_dglos.g_playerInfo.g_MagicData[SafeMagicIndex(*pcur_magic)].frame, 1);
			float charge = *pmagic_cost > 0 ? rt_min(1.0f, float(*pmagic_level) / *pmagic_cost) : 1.0f;
			if (charge < 1.0f) Fill(x, B - SH + 8, SW, (SH - 16) * (1 - charge), Col(10, 8, 12, 0.65f));
			KeyTag(x + 5, B - 7, "Shift", 1);
		}

		//what the action button would do right now
		if (now - s_promptCheckedAt > 120)
		{
			s_promptCheckedAt = now;
			bool bFree = !g_sprite[1].freeze && !g_dglos.g_talkInfo.active && !g_bTransitionActive;
			s_promptSprite = bFree ? FindTalkTarget() : 0;
		}
		int s = s_promptSprite;
		if (s > 0 && g_sprite[s].active && !g_sprite[1].freeze && !g_dglos.g_talkInfo.active && !g_bTransitionActive)
		{
			string verb = (g_sprite[s].brain == 16 || g_sprite[s].brain == 9) ? "Talk" : "Look";
			float kw = TextW("Space", 0.62f) + 8, w = kw + TextW(verb, 0.85f) + 17;
			float px = rt_max(24.0f, rt_min(616.0f - w, g_sprite[s].x - w / 2));
			float py = rt_max(48.0f, float(g_sprite[s].y + g_dglos.g_picInfo[getpic(s)].hardbox.top) - 88);
			FramedPlate(px, py, w, 18, 5, 0.92f);
			KeyTag(px + 5, py + 3.5f, "Space", 1);
			Text(px + kw + 10, py + (18 - TextH(verb, 0.85f)) / 2, verb, 0.85f, Col(255, 240, 206, 1), 1);
		}
	}
}

