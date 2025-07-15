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

#include "cobalt_config.h"
#ifdef ENABLE_AS_CONNECTOR
#include "as_utils.h"
#endif
#include "jansson.h"
#include <stdexcept>
#include <cstdlib>
#include <fstream>
#include <cstring>

#include "logging.h"

std::string get_cobalt_systemproperties()
{
  auto const model_year = std::getenv("COBALT_MODEL_YEAR");
  if(!model_year)
    throw std::runtime_error("Can't get model year");

#ifdef ENABLE_AS_CONNECTOR
  auto const friendly_name = GetAsSetting("cpe.friendlyName");
  auto const model_name = GetAsConfiguration("cpe.modelName");
  auto const brand_name = GetAsConfiguration("apps.youtube.brandName");

  if(!friendly_name || !model_name || !brand_name)
    throw std::runtime_error("Can't get AS cobalt system properties");

  auto json = json_pack("{s:s, s:s, s:s, s:s}",
                        "brandname", brand_name,
                        "modelname", model_name,
                        "friendlyname", friendly_name,
                        "modelyear", model_year);
#else
  auto json = json_pack("{s:s}", "modelyear", model_year);
#endif

  auto json_str =  json_dumps(json, JSON_ENSURE_ASCII);
  std::string const ret(json_str);

  free(json_str);
  json_decref(json);

  return ret;
}

#ifdef ENABLE_AS_CONNECTOR
bool set_language()
{
  auto const lang = GetAsSetting("profile.osdLang");
  if(!lang)
    return false;
  return setenv("LANG", lang, 1) == 0;
}

bool set_timezone()
{
  auto const timezone = GetAsConfiguration("cpe.timezone");
  if(!timezone)
    return false;
  return setenv("TZ", timezone, 1) == 0;
}

std::string get_accessability_settings()
{
  auto const captions_enabled_str = GetAsSetting("profile.subControl");
  auto const high_contrast_enabled_str = GetAsSetting("cpe.useHighContrastUI");

  if(!captions_enabled_str || !high_contrast_enabled_str)
    throw std::runtime_error("Can't get cobalt accessability settings");

  auto const captions_enabled = std::string(captions_enabled_str) == "true";
  auto const high_contrast_enabled = std::string(high_contrast_enabled_str) == "true";

  auto json = json_pack("{s:{s:b, s:s, s:s, s:s, s:s, s:s, s:s, s:s, s:s}, s:{s:b}}"
                       ,"closedcaptions"
                       ,"isenabled",captions_enabled
                       ,"backgroundcolor","White"
                       ,"backgroundopacity","100"
                       ,"characteredgestyle","None"
                       ,"fontcolor","White"
                       ,"fontopacity","100"
                       ,"fontsize","100"
                       ,"windowcolor", "White"
                       ,"windowopacity", "100"
                       ,"textdisplay"
                       ,"ishighcontrasttextenabled", high_contrast_enabled);

  auto json_str =  json_dumps(json, JSON_ENSURE_ASCII);
  std::string const ret(json_str);

  free(json_str);
  json_decref(json);

  return ret;
}

bool set_cert_key_index()
{
  auto key_slot = 1;
  const auto key_slot_str = GetAsConfiguration("apps.youtube.secretKeySlot");

  if (key_slot_str) key_slot = atoi(key_slot_str);
  if(1 > key_slot || 3 < key_slot)
  {
    DBGW(" invalid key slot " << key_slot << " ( " << key_slot_str << ")" << "; resetting to 1");
    key_slot = 1;
  }

  DBG("keySlot " << key_slot);
  // apps.youtube.secretKeySlot is starting from "1" while COBALT_CERT_KEY_INDEX is starting from "0"
  return setenv("COBALT_CERT_KEY_INDEX", std::to_string(key_slot - 1).c_str(), 1) == 0;
}

std::string get_advertisingid_settings()
{
  std::string ifa, ifaType, lmt;

  if (getAdvertisingIdSettings(ifa, ifaType, lmt))
  {
    auto json = json_pack("{s:s, s:s, s:s}",
                          "ifa", ifa.c_str(),
                          "ifa_type", ifaType.c_str(),
                          "lmt", lmt.c_str());

    auto json_str =  json_dumps(json, JSON_ENSURE_ASCII);
    std::string const ret(json_str);

    free(json_str);
    json_decref(json);

    return ret;
  }

  return {};
}

#endif

bool prepare_cert_scope_file()
{
  auto const cert_scope_file_name = std::getenv("COBALT_CERT_SCOPE_FILE_NAME");
  auto const cert_scope = std::getenv("COBALT_CERT_SCOPE");

  if(!cert_scope_file_name || !cert_scope)
    return false;

  std::ofstream cert_file(cert_scope_file_name, std::fstream::out|std::fstream::trunc);
  if(!cert_file.is_open())
    return false;
  cert_file.write(cert_scope, std::strlen(cert_scope));

  return cert_file.good();
}
