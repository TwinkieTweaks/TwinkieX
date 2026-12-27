namespace Dialogs
{
	funcdef void OnButtonPress();
	funcdef void OnCheckboxChecked(bool checked);

	array<Dialog@> g_open;
	int g_nextId = 0;

	class DialogControl
	{
		Dialog@ m_dialog;
		string m_text;
		OnButtonPress@ m_onClicked;

		bool Render() { return false; }
	}

	class DialogButton : DialogControl
	{
		bool Render() override
		{
			if (m_dialog.m_buttonsOnRow > 0) UI::SameLine();
			m_dialog.m_buttonsOnRow++;
			return UI::Button(m_text);
		}
	}

	class DialogCheckbox : DialogControl
	{
		bool m_checked = false;
		OnCheckboxChecked@ m_onChecked;

		bool Render() override
		{
			m_dialog.m_buttonsOnRow = 0;
			bool before = m_checked;
			m_checked = UI::Checkbox(m_text, m_checked);
			if (m_checked != before && m_onChecked !is null) m_onChecked(m_checked);
			return false;
		}
	}

	class Dialog
	{
		int m_id;
		bool m_isClosed = false;
		string m_title;
		string m_text;
		array<DialogControl@> m_controls;
		int m_buttonsOnRow = 0;

		Dialog(const string &in title, const string &in text)
		{
			m_id = g_nextId++;
			m_title = title;
			m_text = text;
		}

		DialogButton@ AddButton(const string &in text, OnButtonPress@ onClicked = null)
		{
			DialogButton@ button = DialogButton();
			@button.m_onClicked = onClicked;
			Attach(button, text);
			return button;
		}

		DialogCheckbox@ AddCheckbox(const string &in text, OnCheckboxChecked@ onChecked = null)
		{
			DialogCheckbox@ checkbox = DialogCheckbox();
			@checkbox.m_onChecked = onChecked;
			Attach(checkbox, text);
			return checkbox;
		}

		private void Attach(DialogControl@ control, const string &in text)
		{
			@control.m_dialog = this;
			control.m_text = text;
			m_controls.InsertLast(control);
		}

		void Render()
		{
			UI::SetNextWindowSize(420, 0, UI::Cond::Always);
			UI::SetNextWindowPos(Display::GetWidth() / 2, Display::GetHeight() / 2, UI::Cond::Appearing, 0.5f, 0.5f);

			DialogControl@ clicked = null;
			if (UI::Begin(m_title + "###Dialog" + m_id, UI::WindowFlags::NoCollapse | UI::WindowFlags::NoSavedSettings | UI::WindowFlags::NoResize))
			{
				UI::TextWrapped(m_text);
				m_buttonsOnRow = 0;
				for (uint i = 0; i < m_controls.Length; i++)
				{
					UI::PushID("control" + i);
					if (m_controls[i].Render()) @clicked = m_controls[i];
					UI::PopID();
				}
			}
			UI::End();

			if (clicked is null) return;
			m_isClosed = true;
			if (clicked.m_onClicked !is null) clicked.m_onClicked();
		}
	}

	Dialog@ Message(const string &in text, OnButtonPress@ onOK = null)
	{
		Dialog@ dialog = Dialog("Message", text);
		dialog.AddButton("OK", onOK);
		g_open.InsertLast(dialog);
		return dialog;
	}

	Dialog@ Question(const string &in text, OnButtonPress@ onYes = null, OnButtonPress@ onNo = null)
	{
		Dialog@ dialog = Dialog("Question", text);
		dialog.AddButton("Yes", onYes);
		dialog.AddButton("No", onNo);
		g_open.InsertLast(dialog);
		return dialog;
	}

	void RenderInterface()
	{
		array<Dialog@> current = g_open;
		for (uint i = 0; i < current.Length; i++) current[i].Render();

		for (int i = int(g_open.Length) - 1; i >= 0; i--)
		{
			if (g_open[i].m_isClosed) g_open.RemoveAt(i);
		}
	}
}
