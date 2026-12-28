// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CONTENT_RENDERER_PEPPER_PEPPER_WRAPPABLE_H_
#define CONTENT_RENDERER_PEPPER_PEPPER_WRAPPABLE_H_

#include "gin/interceptor.h"
#include "v8/include/v8.h"

namespace content {

// A C++ object that scripts see as an object with any properties it likes. V8
// owns it: it's deleted when nobody uses its script object anymore.
//
// This is what's left of gin::DeprecatedWrappable, which Chromium removed. Only
// the main thread of a renderer has these.
class PepperWrappable : public gin::NamedPropertyInterceptor {
 public:
  PepperWrappable(const PepperWrappable&) = delete;
  PepperWrappable& operator=(const PepperWrappable&) = delete;

 protected:
  // One for each class, so that an object of the other one is never mistaken.
  enum class Kind { kPluginObject, kMessageChannel };

  explicit PepperWrappable(Kind kind);
  ~PepperWrappable() override;

  // The script object, made on first use. If that fails, this is deleted.
  v8::MaybeLocal<v8::Object> GetWrapper(v8::Isolate* isolate);

  static PepperWrappable* FromV8(v8::Isolate* isolate,
                                 v8::Local<v8::Value> value,
                                 Kind kind);

 private:
  static v8::Local<v8::FunctionTemplate> GetTemplate(v8::Isolate* isolate,
                                                     Kind kind);
  static PepperWrappable* FromHolder(v8::Local<v8::Object> holder);

  static v8::Intercepted Getter(
      v8::Local<v8::Name> property,
      const v8::PropertyCallbackInfo<v8::Value>& info);
  static v8::Intercepted Setter(
      v8::Local<v8::Name> property,
      v8::Local<v8::Value> value,
      const v8::PropertyCallbackInfo<v8::Boolean>& info);
  static v8::Intercepted Query(
      v8::Local<v8::Name> property,
      const v8::PropertyCallbackInfo<v8::Integer>& info);
  static void Enumerator(const v8::PropertyCallbackInfo<v8::Array>& info);

  static void FirstWeakCallback(
      const v8::WeakCallbackInfo<PepperWrappable>& data);
  static void SecondWeakCallback(
      const v8::WeakCallbackInfo<PepperWrappable>& data);

  const Kind kind_;
  bool dead_ = false;
  v8::Global<v8::Object> wrapper_;
};

}  // namespace content

#endif  // CONTENT_RENDERER_PEPPER_PEPPER_WRAPPABLE_H_
