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
#ifndef __COBAL_CONFIG_H__
#define __COBAL_CONFIG_H__

#include <string>

#ifdef ENABLE_AS_CONNECTOR
bool set_language();
bool set_timezone();
std::string get_accessability_settings();
bool set_cert_key_index();
std::string get_advertisingid_settings();
#endif

std::string get_cobalt_systemproperties();
bool prepare_cert_scope_file();

#endif
