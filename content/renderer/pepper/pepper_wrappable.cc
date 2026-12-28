// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "content/renderer/pepper/pepper_wrappable.h"

#include <array>
#include <string>

#include "base/check_op.h"
#include "gin/converter.h"

namespace content {

namespace {

// Where the object is in its script object.
constexpr int kField = 0;

}  // namespace

PepperWrappable::PepperWrappable(Kind kind) : kind_(kind) {}

PepperWrappable::~PepperWrappable() = default;

v8::MaybeLocal<v8::Object> PepperWrappable::GetWrapper(v8::Isolate* isolate) {
  if (!wrapper_.IsEmpty()) {
    return wrapper_.Get(isolate);
  }
  if (dead_) {
    return {};
  }
  v8::Local<v8::Object> wrapper;
  if (!GetTemplate(isolate, kind_)
           ->InstanceTemplate()
           ->NewInstance(isolate->GetCurrentContext())
           .ToLocal(&wrapper)) {
    delete this;
    return {};
  }
  wrapper->SetAlignedPointerInInternalField(kField, this,
                                            v8::kEmbedderDataTypeTagDefault);
  wrapper_.Reset(isolate, wrapper);
  wrapper_.SetWeak(this, FirstWeakCallback, v8::WeakCallbackType::kParameter);
  return wrapper;
}

// static
PepperWrappable* PepperWrappable::FromV8(v8::Isolate* isolate,
                                         v8::Local<v8::Value> value,
                                         Kind kind) {
  if (value.IsEmpty() || !value->IsObject() ||
      !GetTemplate(isolate, kind)->HasInstance(value)) {
    return nullptr;
  }
  return FromHolder(value.As<v8::Object>());
}

// static
v8::Local<v8::FunctionTemplate> PepperWrappable::GetTemplate(
    v8::Isolate* isolate,
    Kind kind) {
  static std::array<v8::Eternal<v8::FunctionTemplate>, 2> templates;
  v8::Eternal<v8::FunctionTemplate>& eternal =
      templates[static_cast<size_t>(kind)];
  if (eternal.IsEmpty()) {
    v8::Local<v8::FunctionTemplate> result =
        v8::FunctionTemplate::New(isolate);
    result->InstanceTemplate()->SetInternalFieldCount(kField + 1);
    result->InstanceTemplate()->SetHandler(v8::NamedPropertyHandlerConfiguration(
        &Getter, &Setter, &Query, nullptr, &Enumerator, nullptr, nullptr,
        v8::Local<v8::Value>(),
        v8::PropertyHandlerFlags::kOnlyInterceptStrings));
    eternal.Set(isolate, result);
  }
  return eternal.Get(isolate);
}

// static
PepperWrappable* PepperWrappable::FromHolder(v8::Local<v8::Object> holder) {
  CHECK_GT(holder->InternalFieldCount(), kField);
  return static_cast<PepperWrappable*>(
      holder->GetAlignedPointerFromInternalField(
          kField, v8::kEmbedderDataTypeTagDefault));
}

// static
v8::Intercepted PepperWrappable::Getter(
    v8::Local<v8::Name> property,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
  v8::Isolate* isolate = info.GetIsolate();
  PepperWrappable* object = FromHolder(info.Holder());
  std::string name;
  if (!object || !gin::ConvertFromV8(isolate, property, &name)) {
    return v8::Intercepted::kNo;
  }
  v8::Local<v8::Value> result = object->GetNamedProperty(isolate, name);
  if (result.IsEmpty()) {
    return v8::Intercepted::kNo;
  }
  info.GetReturnValue().SetNonEmpty(result);
  return v8::Intercepted::kYes;
}

// static
v8::Intercepted PepperWrappable::Setter(
    v8::Local<v8::Name> property,
    v8::Local<v8::Value> value,
    const v8::PropertyCallbackInfo<v8::Boolean>& info) {
  v8::Isolate* isolate = info.GetIsolate();
  PepperWrappable* object = FromHolder(info.Holder());
  std::string name;
  return object && gin::ConvertFromV8(isolate, property, &name) &&
                 object->SetNamedProperty(isolate, name, value)
             ? v8::Intercepted::kYes
             : v8::Intercepted::kNo;
}

// static
v8::Intercepted PepperWrappable::Query(
    v8::Local<v8::Name> property,
    const v8::PropertyCallbackInfo<v8::Integer>& info) {
  v8::Isolate* isolate = info.GetIsolate();
  PepperWrappable* object = FromHolder(info.Holder());
  std::string name;
  if (!object || !gin::ConvertFromV8(isolate, property, &name) ||
      object->GetNamedProperty(isolate, name).IsEmpty()) {
    return v8::Intercepted::kNo;
  }
  info.GetReturnValue().Set(v8::None);
  return v8::Intercepted::kYes;
}

// static
void PepperWrappable::Enumerator(
    const v8::PropertyCallbackInfo<v8::Array>& info) {
  v8::Isolate* isolate = info.GetIsolate();
  PepperWrappable* object = FromHolder(info.Holder());
  v8::Local<v8::Value> names;
  if (object &&
      gin::TryConvertToV8(isolate, object->EnumerateNamedProperties(isolate),
                          &names)) {
    info.GetReturnValue().Set(names.As<v8::Array>());
  }
}

// static
void PepperWrappable::FirstWeakCallback(
    const v8::WeakCallbackInfo<PepperWrappable>& data) {
  PepperWrappable* object = data.GetParameter();
  object->dead_ = true;
  object->wrapper_.Reset();
  data.SetSecondPassCallback(SecondWeakCallback);
}

// static
void PepperWrappable::SecondWeakCallback(
    const v8::WeakCallbackInfo<PepperWrappable>& data) {
  delete data.GetParameter();
}

}  // namespace content
