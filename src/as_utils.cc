/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2022 Liberty Global Service B.V.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include "jansson.h"
#include "logging.h"
#include "asconnector/asconnector.h"
#include "rdk_debug.h"
#include "websocketclient/WebSocketClient.h"


typedef enum {
  kAsDataTypeSetting,
  kAsDataTypeConfiguration
} AsDataType;

static std::map<std::string, std::string> asConfig;
static std::set<std::string> asPending;
static std::mutex asConnMtx;
static std::condition_variable asConnCv;

class ASConnectorWrapper: private ASConnector::events {
public:
  static std::unique_ptr<ASConnector>& GetConnector() {
    static ASConnectorWrapper instance;
    return instance.asConnector;
  }

  void OnWatchData(ASConnector::DataSource src, const std::string& alias, json_t* object) {
    {
      (void)src;
      std::unique_lock<std::mutex> lk(asConnMtx);

      if (0u == asConfig.count(alias)) {
        DBGW("Unexpected alias: " << alias.c_str());
      } else {

        asPending.erase(alias);

        if (json_is_string(object)) {
          const char* value = NULL;
          if (!(value = json_string_value(object))) {
            DBGE("json_string_value failed: " << alias.c_str());
          } else {
            DBG(alias.c_str() << "->" << value);
            asConfig[alias] = value;
          }
        } else if (json_is_integer(object)) {
          const auto value = json_integer_value(object);
          asConfig[alias] = std::to_string(value);
        } else if (json_is_boolean(object)) {
          const auto value = json_boolean_value(object);
          asConfig[alias] = value ? "true" : "false";
          DBG(alias.c_str() << "->" << value);
        } else {
        DBGE("JSON object type not supported: " << alias);
        }
    }
  }
    asConnCv.notify_all();
  }

private:
  ASConnectorWrapper() {
    rdk_logger_init("/etc/debug.ini");
    asConnector = std::unique_ptr<ASConnector>( new ASConnector("ws://127.0.0.1:10415", *this));
    asConnector->Connect();
  }
  ~ASConnectorWrapper() = default;
  ASConnectorWrapper(const ASConnectorWrapper&) = delete;
  ASConnectorWrapper& operator=(const ASConnectorWrapper&) = delete;
  std::unique_ptr<ASConnector> asConnector;
};

static const char* GetAsData(const std::string& key, const AsDataType type) {
  static const std::string uninitialized = "UNINITIALIZED_DATA";
  std::unique_lock<std::mutex> lk(asConnMtx);
  auto config_iter = asConfig.find(key);

  if (config_iter == asConfig.end() || config_iter->second == uninitialized) {
    auto pending_iter = asPending.find(key);
    if (pending_iter == asPending.end()) {
      // Data has not been requested from AS
      asPending.insert(key);
      asConfig[key] = uninitialized;

      if (type == kAsDataTypeSetting) {
        ASConnectorWrapper::GetConnector()->WatchAPISettings(key, key, key);
      } else if (type == kAsDataTypeConfiguration) {
        ASConnectorWrapper::GetConnector()->WatchAPIConfig(key, key, "");
      }
    }

    bool received = asConnCv.wait_until(lk,
                        std::chrono::steady_clock::now() + std::chrono::seconds(10),
                        [&]() {
                          auto it = asConfig.find(key);
                          return it != asConfig.end() && it->second != uninitialized;
                        });

    if (!received) {
      // Timeout occurred, cleanup and return nullptr
      asPending.erase(key);
      asConfig.erase(key);
      return nullptr;
    }
    // Remove from pending after successful receive
    asPending.erase(key);
  }
  return asConfig[key].c_str();
}

const char* GetAsSetting(const std::string& key) {
  const char* result = GetAsData(key, kAsDataTypeSetting);
  if (!result) {
    DBGE("Failed to get AS setting: " << key);
    return "";
  }
  return result;
}

const char* GetAsConfiguration(const std::string& key) {
  const char* result = GetAsData(key, kAsDataTypeConfiguration);
  if (!result) {
    DBGE("Failed to get AS configuration: " << key);
    return "";
  }
  return result;
}

class AdManagerWsClient
{
public:
    static AdManagerWsClient* getAdManager()
    {
        static AdManagerWsClient instance;
        return &instance;
    }
    AdManagerWsClient(AdManagerWsClient const&) = delete;
    AdManagerWsClient& operator=(AdManagerWsClient const&) = delete;
    ~AdManagerWsClient() = default;
    bool WsGetAdvertisingIdAndExtractValueOfKeys(std::string& ifa, std::string& ifaType, std::string& lmt) const;
private:
    AdManagerWsClient() : _wsAdManagerSocket(new WebSocketClient(true, "ws://127.0.0.1:10415"))
    {
    }
    std::unique_ptr<WebSocketClient> _wsAdManagerSocket;
    constexpr static const char *kAdMngrGetIfaIdEndpoint = "admanager/getAdvertisingId:{\"id\": 0}";
    constexpr static const char *kAdMngrGetIfaIdRspHeader = "admanager/getAdvertisingId:";
};

bool AdManagerWsClient::WsGetAdvertisingIdAndExtractValueOfKeys(std::string& ifa, std::string& ifaType, std::string& lmt) const
{
    std::string responseData;
    json_error_t   jsonError;
    json_t        *jsonTree;
    json_t        *rspObject;
    const char* advertisingIdKey = "ifa";
    const char* advertisingIdType = "ifa_type";
    const char* advertisingOptOutKey = "lmt";

    if (_wsAdManagerSocket->connect())
    {
        _wsAdManagerSocket->setRspHeader(kAdMngrGetIfaIdRspHeader);
        WebSocketClient::rsp_t result = _wsAdManagerSocket->sendGetCommand(kAdMngrGetIfaIdEndpoint, responseData);
        _wsAdManagerSocket->disconnect();
        if (result == WebSocketClient::rsp_t::RSP_OK)
        {
            jsonTree = json_loads(responseData.c_str(), 0, &jsonError);
            if (jsonTree)
            {
                rspObject = json_object_get(jsonTree, advertisingIdKey);
                if (rspObject && json_is_string(rspObject))
                {
                    const char* str = json_string_value(rspObject);
                    if(str)
                    {
                        ifa = str;
                    }
                }
                rspObject = json_object_get(jsonTree, advertisingIdType);
                if (rspObject && json_is_string(rspObject))
                {
                    const char* str = json_string_value(rspObject);
                    if(str)
                    {
                        ifaType = str;
                    }
                }
                rspObject = json_object_get(jsonTree, advertisingOptOutKey);
                if (rspObject && json_is_string(rspObject))
                {
                    const char* str = json_string_value(rspObject);
                    if(str)
                    {
                        lmt = str;
                    }
                }
                json_decref(jsonTree);
            }
        }
        else
        {
            DBGE("Advertising manager response error!");
            return false;
        }
    }
    else
    {
        DBGE("Advertising manager connect error!");
        return false;
    }
    return true;
}

bool getAdvertisingIdSettings(std::string &ifa, std::string &ifaType, std::string &lmt)
{
    return AdManagerWsClient::getAdManager()->WsGetAdvertisingIdAndExtractValueOfKeys(ifa, ifaType, lmt);
}
