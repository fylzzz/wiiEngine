#pragma once

#include "Reflection.h"
#include "imgui.h"


struct ImGuiInspector : FieldVisitor {
	void visit(const char* n, float& f)       override { ImGui::DragFloat(n, &f, 0.05f); }
	void visit(const char* n, int& i)         override { ImGui::DragInt(n, &i); }
	void visit(const char* n, bool& b)        override { ImGui::Checkbox(n, &b); }
	void visit(const char* n, Vector2& v)     override { ImGui::DragFloat2(n, &v.x, 0.05f); }
	void visit(const char* n, Vector3& v)     override { ImGui::DragFloat3(n, &v.x, 0.05f); }
	void visit(const char* n, Rectangle& r)   override { ImGui::DragFloat4(n, &r.x); }
	void visit(const char* n, BoundingBox& b) override {
		ImGui::PushID(n);
		ImGui::TextUnformatted(n);
		ImGui::Indent();
		ImGui::DragFloat3("min", &b.min.x, 0.05f);
		ImGui::DragFloat3("max", &b.max.x, 0.05f);
		ImGui::Unindent();
		ImGui::PopID();
	}
	void visit(const char* n, std::string& s) override { ImGui::Text("%s: %s", n, s.c_str()); }
	void visit(const char* n, Color& c) override {
		float f[4] = { c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f };
		if (ImGui::ColorEdit4(n, f))
			c = { (unsigned char)(f[0] * 255), (unsigned char)(f[1] * 255),
				  (unsigned char)(f[2] * 255), (unsigned char)(f[3] * 255) };
	}
	bool visitEnum(const char* n, int& i) override { return ImGui::InputInt(n, &i); }
	void unknown(const char* n)           override { ImGui::TextDisabled("%s (no editor)", n); }
};