#pragma once
#include "Hydro/Core/Layer.h"

#include <vector>

namespace Hydro
{
	// Regular layers first, overlays after them. Updated bottom-up, events delivered top-down.
	class LayerStack
	{
	public:
		LayerStack() = default;
		~LayerStack();

		void PushLayer(Layer* layer);
		void PushOverlay(Layer* overlay);
		void PopLayer(Layer* layer);
		void PopOverlay(Layer* overlay);

		// Not called by the destructor: Application::Shutdown calls it while the renderer exists.
		void Clear();

		std::vector<Layer*>::iterator begin() { return m_Layers.begin(); }
		std::vector<Layer*>::iterator end() { return m_Layers.end(); }

	private:
		unsigned int m_LayerInsertIndex = 0;
		std::vector<Layer*> m_Layers;
	};
}
