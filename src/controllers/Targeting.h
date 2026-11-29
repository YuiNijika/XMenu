#pragma once

#include <XBase/Json.h>

namespace Controllers::Targeting {

XBase::Json::Value ConfigPayload();
XBase::Json::Value ActionsPayload();
XBase::Json::Value AppearancePayload();
XBase::Json::Value ApplyAppearance(const XBase::Json::Value& params);
void Process();
void ApplyConfig(const XBase::Json::Value& params);
void UpdateLabels();

}
