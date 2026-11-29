#pragma once
#include <Hydro/Core/Base.h>
#include <Hydro/Core/UUID.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	// Pushed after it was applied. Refers to what it changed by something stable (a handle, a UUID), never by a pointer.
	class EditorCommand
	{
	public:
		virtual ~EditorCommand() = default;

		virtual void Undo() = 0;
		virtual void Redo() = 0;
		virtual const char* GetName() const = 0;
		// Roughly, in bytes, for the history's memory budget.
		virtual size_t GetMemorySize() const = 0;
		// 0: none. Only used when HasSelection.
		virtual bool HasSelection() const { return false; }
		virtual UUID GetSelection(bool afterEdit) const { (void)afterEdit; return UUID(0); }
	};

	// Pushing drops the redo list; the oldest steps go past MaxCommands or MaxMemory bytes.
	class EditorCommandStack
	{
	public:
		static constexpr size_t MaxCommands = 200;
		static constexpr size_t MaxMemory = 256u * 1024u * 1024u;

		void Push(Scope<EditorCommand> command);
		bool Undo();
		bool Redo();
		void Clear();

		bool CanUndo() const { return m_Done.empty() == false; }
		bool CanRedo() const { return m_Undone.empty() == false; }
		// Empty when nothing.
		std::string GetUndoName() const;
		std::string GetRedoName() const;
		const EditorCommand* PeekUndo() const { return m_Done.empty() ? nullptr : m_Done.back().get(); }
		const EditorCommand* PeekRedo() const { return m_Undone.empty() ? nullptr : m_Undone.back().get(); }

		// Counts pushes, undos, redos and clears: watchers resync when it moved.
		uint64_t GetChangeCount() const { return m_ChangeCount; }

		// IsModified until the history moves away from this point.
		void MarkSaved();
		// Something changed that isn't in the history: modified until the next save.
		void MarkModified() { m_UntrackedChange = true; }
		bool IsModified() const;

		size_t GetMemorySize() const { return m_MemorySize; }

	private:
		void TrimOldest();

	private:
		// Oldest first
		std::vector<Scope<EditorCommand>> m_Done;
		// Most recently undone last
		std::vector<Scope<EditorCommand>> m_Undone;
		size_t m_MemorySize = 0;
		uint64_t m_ChangeCount = 0;
		// Null: none. The flag: that point can't come back (dropped or untracked).
		const EditorCommand* m_SavedAt = nullptr;
		bool m_SavePointLost = false;
		bool m_UntrackedChange = false;
	};
}
