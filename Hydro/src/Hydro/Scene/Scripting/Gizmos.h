#pragma once

#include "Hydro/Scene/Entity.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace Hydro
{
	class Scene;

	// Drawn in the Editor view without pressing Play, in world space.
	class Gizmos
	{
	public:
		struct LineItem
		{
			glm::vec3 Start{ 0.0f };
			glm::vec3 End{ 0.0f };
			glm::vec4 Color{ 1.0f };
			// pixels
			float Thickness = 2.0f;
		};

		struct LabelItem
		{
			glm::vec3 Position{ 0.0f };
			std::string Text;
			glm::vec4 Color{ 1.0f };
		};

		// Dim when their entity isn't selected, bright when it is.
		static constexpr glm::vec4 Normal{ 0.45f, 0.85f, 1.0f, 0.55f };
		static constexpr glm::vec4 Highlight{ 1.0f, 0.8f, 0.25f, 1.0f };

		void Line(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color = Normal, float thickness = 2.0f);
		// The head lies flat on the ground (XY).
		void Arrow(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color = Normal, float thickness = 2.0f);
		// Flat on the ground (XY).
		void WireCircle(const glm::vec3& centre, float radius, const glm::vec4& color = Normal, int segments = 32);
		// `size` metres across.
		void Cross(const glm::vec3& position, float size = 0.3f, const glm::vec4& color = Normal);
		// With a dark outline.
		void Label(const glm::vec3& position, const std::string& text, const glm::vec4& color = glm::vec4(1.0f));

		bool IsSelected() const { return m_Selected; }
		bool IsSelected(const Entity& entity) const { return (bool)m_SelectedEntity && entity == m_SelectedEntity; }

		const std::vector<LineItem>& GetLines() const { return m_Lines; }
		const std::vector<LabelItem>& GetLabels() const { return m_Labels; }
		bool IsEmpty() const { return m_Lines.empty() && m_Labels.empty(); }
		void Clear();

		void Begin(const Entity& owner, const Entity& selected);

	private:
		std::vector<LineItem> m_Lines;
		std::vector<LabelItem> m_Labels;
		Entity m_SelectedEntity;
		bool m_Selected = false;
	};

	// While editing each script is made for the call with its saved properties (no OnCreate) and destroyed after.
	void CollectScriptGizmos(Scene& scene, const Entity& selected, Gizmos& gizmos);
}
