// This script is automatically included in all plugins.
// It provides a thin temporary compatibility layer of deprecated functions.
// Do not use these functions! They will throw errors, and will not be here forever!

namespace Internal
{
	bool ReportedGlobalTextConversionDeprecation = false;
	void ReportGlobalTextConversionDeprecation()
	{
		if (!ReportedGlobalTextConversionDeprecation) {
			ReportedGlobalTextConversionDeprecation = true;
			error("DEPRECATED: Do not use the global functions for format code conversions! Use Text::StripFormatCodes, Text::StripNonColorFormatCodes, or Text::OpenplanetFormatCodes instead.");
			PrintActiveContextStack(true);
		}
	}

	bool ReportedPluginCoroutineDeprecation = false;
	void ReportPluginCoroutineDeprecation()
	{
		if (!ReportedPluginCoroutineDeprecation) {
			ReportedPluginCoroutineDeprecation = true;
			error("DEPRECATED: Do not use Meta::PluginCoroutine@! Use awaitable@ instead.");
			PrintActiveContextStack(true);
		}
	}

	class DeprecatedCoroutineArrayProxy
	{
		array<Meta::PluginCoroutine@>@ m_coroutines;

		DeprecatedCoroutineArrayProxy(array<Meta::PluginCoroutine@>@ coroutines)
		{
			@m_coroutines = coroutines;
		}

		array<awaitable@> GetAwaitables()
		{
			array<awaitable@> ret;
			ret.Reserve(m_coroutines.Length);
			for (uint i = 0; i < m_coroutines.Length; i++) {
				ret.InsertLast(m_coroutines[i]);
			}
			return ret;
		}
	}

	bool ReportedDefaultFontSizeDeprecation = false;
	void ReportDefaultFontSizeDeprecation()
	{
		if (!ReportedDefaultFontSizeDeprecation) {
			ReportedDefaultFontSizeDeprecation = true;
			error("DEPRECATED: Do not use UI::Font::DefaultN (remove N) anymore - new correct usage: UI::PushFont(UI::Font::Default, N) or UI::PushFont(null, N) or UI::PushFontSize(N)");
			PrintActiveContextStack(true);
		}
	}

	bool ReportedDrawSizeDeprecation = false;
	void ReportDrawSizeDeprecation()
	{
		if (!ReportedDrawSizeDeprecation) {
			ReportedDrawSizeDeprecation = true;
			error("DEPRECATED: Do not use the Draw namespace anymore! GetWidth and GetHeight have moved to the Display namespace.");
			PrintActiveContextStack(true);
		}
	}

	bool ReportedDrawMeasureStringDeprecation = false;
	void ReportDrawMeasureStringDeprecation()
	{
		if (!ReportedDrawMeasureStringDeprecation) {
			ReportedDrawMeasureStringDeprecation = true;
			error("DEPRECATED: Do not use the Draw namespace anymore! MeasureString has moved to the UI namespace.");
			PrintActiveContextStack(true);
		}
	}

	bool ReportedStringNamespaceDeprecation = false;
	void ReportStringNamespaceDeprecation()
	{
		if (!ReportedStringNamespaceDeprecation) {
			ReportedStringNamespaceDeprecation = true;
			error("DEPRECATED: Do not use the string namespace anymore! string::Join and string::Repeat have moved to the Text namespace.");
			PrintActiveContextStack(true);
		}
	}

}

string StripFormatCodes(const string &in s)
{
	Internal::ReportGlobalTextConversionDeprecation();
	return Text::StripFormatCodes(s);
}

string ColoredString(const string &in s)
{
	Internal::ReportGlobalTextConversionDeprecation();
	return Text::OpenplanetFormatCodes(s);
}


namespace Meta
{
	class@ PluginCoroutine
	{
		private awaitable@ m_awaitable;

		PluginCoroutine(awaitable@ awaitable)
		{
			Internal::ReportPluginCoroutineDeprecation();
			@m_awaitable = awaitable;
		}

		bool IsRunning() { return m_awaitable.IsRunning(); }
		void WithRunContext(RunContext rc) { m_awaitable.WithRunContext(rc); }

		awaitable@ opImplCast() { return m_awaitable; }
	}
}

void await(Internal::DeprecatedCoroutineArrayProxy ap)
{
	Internal::ReportPluginCoroutineDeprecation();
	await(ap.GetAwaitables());
}

namespace UI
{
	namespace Font
	{
		Font@ get_Default20()
		{
			Internal::ReportDefaultFontSizeDeprecation();
			return get_Default();
		}

		Font@ get_Default26()
		{
			Internal::ReportDefaultFontSizeDeprecation();
			return get_Default();
		}
	}
}

namespace Draw
{
	int GetWidth()
	{
		Internal::ReportDrawSizeDeprecation();
		return Display::GetWidth();
	}

	int GetHeight()
	{
		Internal::ReportDrawSizeDeprecation();
		return Display::GetHeight();
	}

	vec2 MeasureString(const string &in str, UI::Font@ font = null, float size = 0.0f, float wrapWidth = 0.0f)
	{
		Internal::ReportDrawMeasureStringDeprecation();
		return UI::MeasureString(str, font, size, wrapWidth);
	}
}

namespace string
{
	// This is shared because some plugins were using this in shared functions
	shared string Join(const array<string> &in arr, const string &in delimiter)
	{
		error("DEPRECATED: Do not use the string namespace anymore! string::Join and string::Repeat have moved to the Text namespace.");
		PrintActiveContextStack(true);
		return Text::Join(arr, delimiter);
	}

	string Repeat(const string &in str, int count)
	{
		Internal::ReportStringNamespaceDeprecation();
		return Text::Repeat(str, count);
	}
}

namespace Net
{
	class SecureSocket
	{
		private Socket@ m_socket;

		SecureSocket()
		{
			error("DEPRECATED: Do not use Net::SecureSocket! Use Net::Socket with the \"secure\" parameter in Connect() set to true.");
			PrintActiveContextStack(true);
			@m_socket = Socket();
		}

		bool Connect(const string &in host, uint16 port) { return m_socket.Connect(host, port, true); }
		bool Connecting() { return !m_socket.IsReady(); }

		void Close() { m_socket.Close(); }
		bool CanRead() { return m_socket.CanRead(); }
		bool CanWrite() { return m_socket.CanWrite(); }
		int Available() { return m_socket.Available(); }
		string ReadRaw(int bytes) { return m_socket.ReadRaw(bytes); }
		bool ReadLine(string &out str) { return m_socket.ReadLine(str); }
		bool WriteRaw(const string &in str) { return m_socket.WriteRaw(str); }

		int8 ReadInt8() { return m_socket.ReadInt8(); }
		int16 ReadInt16() { return m_socket.ReadInt16(); }
		int32 ReadInt32() { return m_socket.ReadInt32(); }
		int64 ReadInt64() { return m_socket.ReadInt64(); }

		uint8 ReadUint8() { return m_socket.ReadUint8(); }
		uint16 ReadUint16() { return m_socket.ReadUint16(); }
		uint32 ReadUint32() { return m_socket.ReadUint32(); }
		uint64 ReadUint64() { return m_socket.ReadUint64(); }

		float ReadFloat() { return m_socket.ReadFloat(); }
		double ReadDouble() { return m_socket.ReadDouble(); }

		bool Write(int8 x) { return m_socket.Write(x); }
		bool Write(int16 x) { return m_socket.Write(x); }
		bool Write(int32 x) { return m_socket.Write(x); }
		bool Write(int64 x) { return m_socket.Write(x); }

		bool Write(uint8 x) { return m_socket.Write(x); }
		bool Write(uint16 x) { return m_socket.Write(x); }
		bool Write(uint32 x) { return m_socket.Write(x); }
		bool Write(uint64 x) { return m_socket.Write(x); }

		bool Write(float x) { return m_socket.Write(x); }
		bool Write(double x) { return m_socket.Write(x); }

		bool Write(const string &in x) { return m_socket.Write(x); }
		bool Write(MemoryBuffer &in b, IntSize size = 0) { return m_socket.Write(b, size); }
	}
}
