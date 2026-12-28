// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "content/browser/plugin_service_impl.h"

#include <string>

#include "base/files/file_path.h"
#include "content/browser/plugin_list.h"
#include "content/browser/ppapi_plugin_process_host.h"
#include "content/common/pepper_plugin_list.h"
#include "content/common/renderer.mojom.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/browser/plugin_service_filter.h"
#include "content/public/browser/render_process_host.h"
#include "content/public/common/content_client.h"
#include "content/public/common/webplugininfo.h"

namespace content {

// static
PluginService* PluginService::GetInstance() {
  return PluginServiceImpl::GetInstance();
}

void PluginService::PurgePluginListCache(BrowserContext* browser_context) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  for (RenderProcessHost::iterator it = RenderProcessHost::AllHostsIterator();
       !it.IsAtEnd(); it.Advance()) {
    RenderProcessHost* host = it.GetCurrentValue();
    if (!browser_context || host->GetBrowserContext() == browser_context)
      host->GetRendererInterface()->PurgePluginListCache();
  }
}

// static
PluginServiceImpl* PluginServiceImpl::GetInstance() {
  return base::Singleton<PluginServiceImpl>::get();
}

PluginServiceImpl::PluginServiceImpl() = default;

PluginServiceImpl::~PluginServiceImpl() = default;

void PluginServiceImpl::Init() {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  RegisterPlugins();
}

void PluginServiceImpl::GetPluginInfoArray(
    const GURL& url,
    const std::string& mime_type,
    std::vector<WebPluginInfo>* plugins,
    std::vector<std::string>* actual_mime_types) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  PluginList::Singleton()->GetPluginInfoArray(url, mime_type, plugins,
                                              actual_mime_types);
}

bool PluginServiceImpl::HasPlugin(content::BrowserContext* browser_context,
                                  const GURL& url,
                                  const std::string& mime_type) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  std::vector<WebPluginInfo> plugins;
  GetPluginInfoArray(url, mime_type, &plugins, /*actual_mime_types=*/nullptr);

  for (const auto& plugin : plugins) {
    if (!filter_ || filter_->IsPluginAvailable(browser_context, plugin)) {
      return true;
    }
  }
  return false;
}

std::optional<WebPluginInfo> PluginServiceImpl::GetPluginInfoByPathForTesting(
    const base::FilePath& plugin_path) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  for (const WebPluginInfo& plugin :
       PluginList::Singleton()->GetPluginsForTesting()) {
    if (plugin.path == plugin_path) {
      return plugin;
    }
  }

  return std::nullopt;
}

const std::vector<WebPluginInfo>& PluginServiceImpl::GetPlugins() {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  return PluginList::Singleton()->GetPlugins();
}

void PluginServiceImpl::RegisterPlugins() {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  // PPAPI revival: parse --register-pepper-plugins (Flash) into the plugin
  // list, as Chromium 138 did here. The result is stored separately because
  // 156's plugin list only carries WebPluginInfo (no permissions / plugin
  // type).
  ComputePepperPluginList(&pepper_plugins_);

  GetContentClient()->AddPlugins(&plugins_);
  for (const auto& plugin : plugins_) {
    // The Pepper ones are in pepper_plugins_ too.
    if (!plugin.is_pepper_plugin()) {
      RegisterInternalPlugin(plugin);
    }
  }
  for (const auto& pepper : pepper_plugins_) {
    RegisterInternalPlugin(pepper.ToWebPluginInfo());
  }
}

void PluginServiceImpl::SetFilter(PluginServiceFilter* filter) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  filter_ = filter;
}

PluginServiceFilter* PluginServiceImpl::GetFilter() {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  return filter_;
}

void PluginServiceImpl::RegisterInternalPlugin(const WebPluginInfo& info) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  PluginList::Singleton()->RegisterInternalPlugin(info);
}

void PluginServiceImpl::UnregisterInternalPlugin(const base::FilePath& path) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  PluginList::Singleton()->UnregisterInternalPlugin(path);
}

std::vector<WebPluginInfo> PluginServiceImpl::GetInternalPluginsForTesting() {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  return PluginList::Singleton()->GetInternalPluginsForTesting();
}

// PPAPI revival: pepper plugin process management, removed in M140+.

const ContentPluginInfo* PluginServiceImpl::GetRegisteredPluginInfo(
    const base::FilePath& plugin_path) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);
  for (const auto& plugin : pepper_plugins_) {
    if (plugin.path == plugin_path) {
      return &plugin;
    }
  }
  // Pepper plugins may be registered late (Flash passed via
  // --register-pepper-plugins); build the plugin info on demand.
  const WebPluginInfo* webplugin_info = nullptr;
  for (const auto& plugin : plugins_) {
    if (plugin.path == plugin_path) {
      webplugin_info = &plugin;
      break;
    }
  }
  if (!webplugin_info) {
    return nullptr;
  }
  ContentPluginInfo new_pepper_info;
  if (!MakePepperPluginInfo(*webplugin_info, &new_pepper_info)) {
    return nullptr;
  }
  pepper_plugins_.push_back(new_pepper_info);
  return &pepper_plugins_.back();
}

void PluginServiceImpl::RegisterPluginCrash(const base::FilePath& path) {
  // 156 removed PluginService::IsPluginUnstable(), so there is no consumer for
  // crash statistics; keep the entry point because PpapiPluginProcessHost calls
  // it on plugin crashes.
  (void)path;
}

PpapiPluginProcessHost* PluginServiceImpl::FindPpapiPluginProcess(
    const base::FilePath& plugin_path,
    const base::FilePath& profile_data_directory,
    const std::optional<url::Origin>& origin_lock) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  for (PpapiPluginProcessHostIterator iter; !iter.Done(); ++iter) {
    if (iter->plugin_path() == plugin_path &&
        iter->profile_data_directory() == profile_data_directory &&
        (!iter->origin_lock() || iter->origin_lock() == origin_lock)) {
      return *iter;
    }
  }
  return nullptr;
}

int PluginServiceImpl::CountPpapiPluginProcessesForProfile(
    const base::FilePath& plugin_path,
    const base::FilePath& profile_data_directory) {
  int count = 0;
  for (PpapiPluginProcessHostIterator iter; !iter.Done(); ++iter) {
    if (iter->plugin_path() == plugin_path &&
        iter->profile_data_directory() == profile_data_directory) {
      ++count;
    }
  }
  return count;
}

PpapiPluginProcessHost* PluginServiceImpl::FindOrStartPpapiPluginProcess(
    int render_process_id,
    const base::FilePath& plugin_path,
    const base::FilePath& profile_data_directory,
    const std::optional<url::Origin>& origin_lock) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  if (filter_ && !filter_->CanLoadPlugin(render_process_id, plugin_path)) {
    VLOG(1) << "Not allowed to load: " << plugin_path.MaybeAsASCII();
    return nullptr;
  }

  const ContentPluginInfo* info = GetRegisteredPluginInfo(plugin_path);
  if (!info) {
    VLOG(1) << "Unable to find ppapi plugin registration for: "
            << plugin_path.MaybeAsASCII();
    return nullptr;
  }

  PpapiPluginProcessHost* plugin_host =
      FindPpapiPluginProcess(plugin_path, profile_data_directory, origin_lock);
  if (plugin_host) {
    return plugin_host;
  }

  if (origin_lock.has_value() && CountPpapiPluginProcessesForProfile(
                                     plugin_path, profile_data_directory) >=
                                     max_ppapi_processes_per_profile_) {
    return nullptr;
  }

  plugin_host = PpapiPluginProcessHost::CreatePluginHost(
      *info, profile_data_directory, origin_lock);
  if (!plugin_host) {
    VLOG(1) << "Unable to create ppapi plugin process for: "
            << plugin_path.MaybeAsASCII();
  }
  return plugin_host;
}

void PluginServiceImpl::OpenChannelToPpapiPlugin(
    int render_process_id,
    const base::FilePath& plugin_path,
    const base::FilePath& profile_data_directory,
    const std::optional<url::Origin>& origin_lock,
    PpapiPluginProcessHost::PluginClient* client) {
  CHECK_CURRENTLY_ON(BrowserThread::UI, base::NotFatalUntil::M159);

  PpapiPluginProcessHost* plugin_host = FindOrStartPpapiPluginProcess(
      render_process_id, plugin_path, profile_data_directory, origin_lock);
  if (plugin_host) {
    plugin_host->OpenChannelToPlugin(client);
  } else {
    client->OnPpapiChannelOpened(IPC::ChannelHandle(), base::kNullProcessId, 0);
  }
}

}  // namespace content
