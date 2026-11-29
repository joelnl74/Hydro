#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	enum class DataMessageSeverity : uint8_t
	{
		// The data works, but something needs a look (an unknown kept key, a value outside its Range)
		Warning,
		// Something is broken (a missing row, an unknown enum name, a duplicate row ID)
		Error
	};

	struct DataMessage
	{
		DataMessageSeverity Severity = DataMessageSeverity::Error;
		// The row's ID; empty for a definition or the file itself.
		std::string Row;
		// "Stock[2].Item"; empty for the file or the whole row.
		std::string Path;
		std::string Text;

		std::string ToString() const;
	};

	class DataReport
	{
	public:
		void AddError(const std::string& row, const std::string& path, const std::string& text);
		void AddWarning(const std::string& row, const std::string& path, const std::string& text);

		const std::vector<DataMessage>& GetMessages() const { return m_Messages; }
		size_t GetErrorCount() const;
		size_t GetWarningCount() const;
		bool HasErrors() const { return GetErrorCount() > 0; }
		bool IsEmpty() const { return m_Messages.empty(); }

		// "Valid", "2 warnings", "1 error, 2 warnings".
		std::string GetSummary() const;

		void Append(const DataReport& other);
		void Log(const std::string& source) const;

	private:
		std::vector<DataMessage> m_Messages;
	};
}
