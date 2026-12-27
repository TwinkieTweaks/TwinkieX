interface IPatch
{
	string GetName();
	bool IsApplied();
	void SetApplied(bool apply);
	void Apply();
	void Revert();
}

class PatternPatch : IPatch
{
	string m_pattern;
	string m_patch;

	IntPtr m_pointer;
	bool m_applied;
	string m_backup;

	PatternPatch(const string &in pattern, const string &in patch)
	{
		m_pattern = pattern;
		m_patch = patch;
	}

	string GetName() { return "???"; }
	bool IsApplied() { return m_applied; }

	void SetApplied(bool apply)
	{
		if (apply && !m_applied) {
			Apply();
		} else if (!apply && m_applied) {
			Revert();
		}
	}

	void Apply()
	{
		if (m_applied) {
			print("Already applied!");
			return;
		}

		if (m_pointer == 0) {
			m_pointer = Dev::FindPattern(m_pattern);

			if (m_pointer == 0) {
				print("Couldn't find pattern!");
				return;
			}
		}

		m_backup = Dev::Patch(m_pointer, m_patch);
		m_applied = true;
		print("Patched! Backup: \"" + m_backup + "\"");
	}

	void Revert()
	{
		if (!m_applied) {
			print("Not yet applied!");
			return;
		}

		if (m_backup == "") {
			print("There is no backup!");
			return;
		}

		if (m_pointer == 0) {
			print("There is no pointer!");
			return;
		}

		Dev::Patch(m_pointer, m_backup);
		m_applied = false;
		print("Patch reverted!");
	}
}

class MultiPatch : IPatch
{
	array<IPatch@> m_patches;

	string GetName() { return "???"; }

	bool IsApplied()
	{
		for (uint i = 0; i < m_patches.Length; i++)
		{
			if (!m_patches[i].IsApplied()) {
				return false;
			}
		}
		return true;
	}

	void SetApplied(bool apply)
	{
		if (apply && !IsApplied()) {
			Apply();
		} else if (!apply && IsApplied()) {
			Revert();
		}
	}

	void Apply()
	{
		for (uint i = 0; i < m_patches.Length; i++) {
			m_patches[i].Apply();
		}

		if (!IsStable()) {
			print("Multi patch is in an unstable state!");
		}
	}

	void Revert()
	{
		for (uint i = 0; i < m_patches.Length; i++) {
			m_patches[i].Revert();
		}

		if (!IsStable()) {
			print("Multi patch is in an unstable state!");
		}
	}

	bool IsStable()
	{
		if (m_patches.Length == 0) {
			return true;
		}

		bool firstApplied = m_patches[0].IsApplied();
		for (uint i = 0; i < m_patches.Length; i++) {
			if (m_patches[i].IsApplied() != firstApplied) {
				return false;
			}
		}

		return true;
	}

	void AddPattern(const string &in pattern, const string &in patch)
	{
		m_patches.InsertLast(PatternPatch(pattern, patch));
	}
}
