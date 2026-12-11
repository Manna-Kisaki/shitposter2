/*
	THIS FILE IS A PART OF RDR 2 SCRIPT HOOK SDK
				http://dev-c.com
			(C) Alexander Blade 2019
*/

#include "scriptmenu.h"


// Xbox controller input is polled centrally once per script tick.
// We avoid synthesizing keyboard events: ScriptHook's keyboard hook does not
// reliably receive keybd_event input.
namespace
{
	WORD g_padButtons = 0;
	WORD g_padPressed = 0;
	bool g_menuTogglePressed = false;
	bool g_previousMenuCombo = false;
}

void MenuInput::Update()
{
	WORD currentButtons = 0;
	XINPUT_STATE state = {};

	// Poll all XInput slots so a controller is not required to be player 1.
	for (DWORD userIndex = 0; userIndex < XUSER_MAX_COUNT; ++userIndex)
	{
		if (XInputGetState(userIndex, &state) == ERROR_SUCCESS)
		{
			currentButtons = state.Gamepad.wButtons;
			break;
		}
	}

	g_padPressed = static_cast<WORD>(currentButtons & ~g_padButtons);
	g_padButtons = currentButtons;

	const bool comboNow =
		(currentButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0 &&
		(currentButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0;
	const bool comboPressed = comboNow && !g_previousMenuCombo;
	g_previousMenuCombo = comboNow;

	// Keyboard and controller are independent inputs and can be mixed freely.
	g_menuTogglePressed = comboPressed || IsKeyJustDown(VK_F5);
}

bool MenuInput::MenuSwitchPressed()
{
	const bool pressed = g_menuTogglePressed;
	g_menuTogglePressed = false;
	return pressed;
}

MenuInputButtonState MenuInput::GetButtonState()
{
	const bool rbHeld = (g_padButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;

	return {
		(g_padPressed & XINPUT_GAMEPAD_A) != 0 || IsKeyJustDown(VK_RETURN),
		(g_padPressed & XINPUT_GAMEPAD_B) != 0 || IsKeyJustDown(VK_BACK),
		(g_padPressed & XINPUT_GAMEPAD_DPAD_UP) != 0 || IsKeyJustDown(VK_NUMPAD8),
		(!rbHeld && (g_padPressed & XINPUT_GAMEPAD_DPAD_DOWN) != 0) || IsKeyJustDown(VK_NUMPAD2),
		(g_padPressed & XINPUT_GAMEPAD_DPAD_LEFT) != 0 || IsKeyJustDown(VK_NUMPAD4),
		(g_padPressed & XINPUT_GAMEPAD_DPAD_RIGHT) != 0 || IsKeyJustDown(VK_NUMPAD6)
	};
}

void DrawText(float x, float y, char *str)
{
	UI::DRAW_TEXT(GAMEPLAY::CREATE_STRING(10, "LITERAL_STRING", str), x, y);
}

void DrawRect(float lineLeft, float lineTop, float lineWidth, float lineHeight, int r, int g, int b, int a)
{
	GRAPHICS::DRAW_RECT((lineLeft + (lineWidth * 0.5f)), (lineTop + (lineHeight * 0.5f)), lineWidth, lineHeight, r, g, b, a, 0, 0);
}

void MenuItemBase::WaitAndDraw(int ms)
{
	DWORD time = GetTickCount() + ms;
	bool waited = false;
	while (GetTickCount() < time || !waited)
	{
		WAIT(0);
		waited = true;
		if (auto menu = GetMenu())
			menu->OnDraw();
	}
}

void MenuItemBase::SetStatusText(string text, int ms)
{
	MenuController *controller;
	if (m_menu && (controller = m_menu->GetController()))
		controller->SetStatusText(text, ms);
}

void MenuItemBase::OnDraw(float lineTop, float lineLeft, bool active)
{
	// text
	ColorRgba color = active ? m_colorTextActive : m_colorText;
	UI::SET_TEXT_SCALE(0.0, m_lineHeight * 8.0f);
	UI::SET_TEXT_COLOR_RGBA(color.r, color.g, color.b, color.a);
	UI::SET_TEXT_CENTRE(0);
	UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
	DrawText(lineLeft + m_textLeft, lineTop + m_lineHeight / 4.5f, const_cast<char *>(GetCaption().c_str()));
	// rect
	color = active ? m_colorRectActive : m_colorRect;
	DrawRect(lineLeft, lineTop, m_lineWidth, m_lineHeight, color.r, color.g, color.b, color.a);
}

void MenuItemSwitchable::OnDraw(float lineTop, float lineLeft, bool active)
{	
	MenuItemDefault::OnDraw(lineTop, lineLeft, active);
	float lineWidth = GetLineWidth();
	float lineHeight = GetLineHeight();
	ColorRgba color = active ? GetColorTextActive() : GetColorText();
	UI::SET_TEXT_SCALE(0.0, lineHeight * 8.0f);
	UI::SET_TEXT_COLOR_RGBA(color.r, color.g, color.b, static_cast<int>(color.a / 1.1f));
	UI::SET_TEXT_CENTRE(0);
	UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
	DrawText(lineLeft + lineWidth - lineWidth / 6.35f, lineTop + lineHeight / 4.8f, GetState() ? "[Y]" : "[N]");
}

void MenuItemMenu::OnDraw(float lineTop, float lineLeft, bool active)
{
	MenuItemDefault::OnDraw(lineTop, lineLeft, active);
	float lineWidth = GetLineWidth();
	float lineHeight = GetLineHeight();
	ColorRgba color = active ? GetColorTextActive() : GetColorText();
	UI::SET_TEXT_SCALE(0.0, lineHeight * 8.0f);
	UI::SET_TEXT_COLOR_RGBA(color.r, color.g, color.b, color.a / 2);
	UI::SET_TEXT_CENTRE(0);
	UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
	DrawText(lineLeft + lineWidth - lineWidth / 8, lineTop + lineHeight / 3.5f, "*");
}



void MenuItemMenu::OnSelect()
{
	if (auto parentMenu = GetMenu())
		if (auto controller = parentMenu->GetController())
			controller->PushMenu(m_menu);
}

void MenuBase::OnDraw()
{
	float lineTop = MenuBase_menuTop;
	float lineLeft = MenuBase_menuLeft;
	if (m_itemTitle->GetClass() == eMenuItemClass::ListTitle)
		reinterpret_cast<MenuItemListTitle *>(m_itemTitle)->
			SetCurrentItemInfo(GetActiveItemIndex() + 1, static_cast<int>(m_items.size()));
	m_itemTitle->OnDraw(lineTop, lineLeft, false);
	lineTop += m_itemTitle->GetLineHeight();
	for (int i = 0; i < MenuBase_linesPerScreen; i++)
	{
		int itemIndex = m_activeScreenIndex * MenuBase_linesPerScreen + i;
		if (itemIndex == m_items.size())
			break;
		MenuItemBase *item = m_items[itemIndex];
		item->OnDraw(lineTop, lineLeft, m_activeLineIndex == i);
		lineTop += item->GetLineHeight() - item->GetLineHeight() * MenuBase_lineOverlap;
	}
}

int MenuBase::OnInput()
{
	const int itemCount = static_cast<int>(m_items.size());
	const int itemsLeft = itemCount % MenuBase_linesPerScreen;
	const int screenCount = itemCount / MenuBase_linesPerScreen + (itemsLeft ? 1 : 0);
	const int lineCountLastScreen = itemsLeft ? itemsLeft : MenuBase_linesPerScreen;

	auto buttons = MenuInput::GetButtonState();	

	int waitTime = 0;

	if (buttons.a || buttons.b || buttons.up || buttons.down || buttons.l || buttons.r)
	{
		MenuInput::MenuInputBeep();
		waitTime = buttons.b ? 200 : 150;
	}

	if (buttons.a)
	{
		int activeItemIndex = GetActiveItemIndex();
		m_items[activeItemIndex]->OnSelect();
	} else
	if (buttons.b)
	{ 
		if (auto controller = GetController())
			controller->PopMenu();
	} else		
	if (buttons.up || buttons.l)
	{
		if (m_activeLineIndex-- == 0)
		{
			if (m_activeScreenIndex == 0)
			{
				m_activeScreenIndex = screenCount - 1;
				m_activeLineIndex = lineCountLastScreen - 1;
			} else
			{
				m_activeScreenIndex--;
				m_activeLineIndex = MenuBase_linesPerScreen - 1;
			}
		}
	} else
	if (buttons.down || buttons.r)
	{
		m_activeLineIndex++;
		if (m_activeLineIndex == ((m_activeScreenIndex == (screenCount - 1)) ? lineCountLastScreen : MenuBase_linesPerScreen))
		{
			if (m_activeScreenIndex == screenCount - 1)
				m_activeScreenIndex = 0;
			else
				m_activeScreenIndex++;
			m_activeLineIndex = 0;
		}
	}

	return waitTime;
}

void MenuController::DrawStatusText()
{
	if (GetTickCount() < m_statusTextMaxTicks)
	{
		UI::SET_TEXT_SCALE(0.55, 0.55);
		UI::SET_TEXT_COLOR_RGBA(255, 255, 255, 255);
		UI::SET_TEXT_CENTRE(1);
		UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
		DrawText(0.5, 0.5, const_cast<char *>(m_statusText.c_str()));
	}
}