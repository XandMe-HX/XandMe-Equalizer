-- OBS Studio 33.0.3 x64, Windows. Controller only. Never processes PCM in Lua.
-- SPDX-License-Identifier: GPL-2.0-or-later
local obs = obslua
local selected, chosen = "", ""
local nativeOptions={suppression="rnnoise",gate=false,upward=false,polarity=false}
local status = "Pilih sumber mic. Gunakan koleksi uji dengan sumber terpisah."
local spec = {
    {"gain_filter",             "XM 01  Gain",       [[{"db":3.0}]]},
    {"noise_suppress_filter_v2","XM 02  RNNoise",    [[{"method":"rnnoise"}]]},
    {"expander_filter",         "XM 03  Expander",   [[{"presets":"expander","threshold":-55.0,"ratio":1.5,"attack_time":5,"release_time":120,"output_gain":0.0,"detector":"RMS"}]]},
    {"compressor_filter",       "XM 04  Kompresor",  [[{"ratio":2.5,"threshold":-18.0,"attack_time":8,"release_time":120,"output_gain":2.0,"sidechain_source":"none"}]]},
    {"basic_eq_filter",         "XM 05  EQ 3 band",  [[{"low":0.0,"mid":0.0,"high":0.0}]]},
    {"limiter_filter",          "XM 06  Limiter",    [[{"threshold":-1.0,"release_time":80}]]}
}
local vstName = "XM 05b  VST 2.x"
local function isMic(s)
    return s ~= nil and obs.obs_source_get_unversioned_id(s) == "wasapi_input_capture"
        and not obs.obs_source_removed(s)
end

local function hasMethod(wanted)
    local props = obs.obs_get_source_properties("noise_suppress_filter_v2")
    if not props then return false end
    local method = obs.obs_properties_get(props,"method")
    local found = false
    if method then
        for n=0,obs.obs_property_list_item_count(method)-1 do
            if obs.obs_property_list_item_string(method,n)==wanted then found=true end
        end
    else
        -- RNNoise-only builds may have no method selector.
        local defaults = obs.obs_get_source_defaults("noise_suppress_filter_v2")
        if defaults then
            found = obs.obs_data_get_string(defaults,"method")==wanted
            obs.obs_data_release(defaults)
        end
    end
    obs.obs_properties_destroy(props)
    return found
end

local function makeFilter(row)
    if not obs.obs_source_get_display_name(row[1]) then return nil end
    local cfg=obs.obs_data_create_from_json(row[3])
    if not cfg then return nil end
    local f=obs.obs_source_create_private(row[1],row[2],cfg)
    obs.obs_data_release(cfg)
    return f
end

local function apply(mic, includeVst, options)
    if not isMic(mic) then return false,"Pilih sumber Tangkap Input Audio WASAPI." end
    if obs.obs_source_filter_count(mic)~=0 then
        return false,"Filter lama tetap utuh. Gunakan sumber mic baru tanpa filter atau buka Filter OBS."
    end
    options=options or {suppression="rnnoise"}
    local method=options.suppression or "rnnoise"
    if method~="rnnoise" and method~="speex" and method~="none" then return false,"Metode tidak valid." end
    if method~="none" and not hasMethod(method) then return false,"Metode suppression tidak tersedia: "..method end
    local chain={}
    for i,row in ipairs(spec) do
        if i==2 then
            if method=="rnnoise" then table.insert(chain,row)
            elseif method=="speex" then table.insert(chain,{"noise_suppress_filter_v2","XM 02  Speex",[[{"method":"speex","suppress_level":-15}]]}) end
            if options.gate then table.insert(chain,{"noise_gate_filter","XM 02b  Noise Gate",[[{"open_threshold":-55,"close_threshold":-65,"attack_time":10,"hold_time":200,"release_time":180}]]}) end
        elseif i==6 then
            if options.upward then table.insert(chain,{"upward_compressor_filter","XM 05c  Upward",[[{"ratio":0.5,"threshold":-24,"attack_time":10,"release_time":80,"output_gain":0,"detector":"RMS","knee_width":10}]]}) end
            if options.polarity then table.insert(chain,{"invert_polarity_filter","XM 05d  Invert Polarity","{}"}) end
            if includeVst then table.insert(chain,{"vst_filter",vstName,"{}"}) end
            table.insert(chain,row)
        else table.insert(chain,row) end
    end
    local pending={}
    local function finish(ok,note)
        for _,f in ipairs(pending) do
            if not ok and obs.obs_source_filter_get_index(mic,f)>=0 then
                obs.obs_source_filter_remove(mic,f)
            end
            obs.obs_source_release(f)
        end
        return ok,note
    end
    local function prepare(row)
        local f=makeFilter(row)
        if not f then return false end
        table.insert(pending,f)
        return true
    end
    for _,row in ipairs(chain) do
        if not prepare(row) then return finish(false,"Tidak tersedia: "..row[1]) end
    end
    if obs.obs_source_filter_count(mic)~=0 then return finish(false,"Sumber berubah. Dibatalkan.") end
    for _,f in ipairs(pending) do obs.obs_source_filter_add(mic,f) end
    for i,f in ipairs(pending) do
        if obs.obs_source_filter_get_index(mic,f)~=#pending-i then
            return finish(false,"Urutan tidak sesuai. Filter baru dilepas.")
        end
    end
    if includeVst then
        return finish(true,"Rantai terpasang. Di Filter OBS pilih XM 05b, lalu pilih DLL VST2 x64 tepercaya.")
    end
    return finish(true,tostring(#chain).." filter asli OBS terpasang. Atur tiap filter di jendela Filter OBS.")
end

local function editor(mic)
    local name = chosen~="" and chosen or vstName
    local f=obs.obs_source_get_filter_by_name(mic,name)
    if not f then return false,"Pilih filter VST, atau tambahkan slot VST di Filter OBS." end
    if obs.obs_source_get_unversioned_id(f)~="vst_filter" then
        obs.obs_source_release(f)
        return false,"Pilihan tersebut bukan filter VST 2.x."
    end
    local props=obs.obs_source_properties(f)
    local b=props and obs.obs_properties_get(props,"open_vst_settings")
    local ok=b and obs.obs_property_visible(b) and obs.obs_property_enabled(b)
    if ok then
        -- obs-vst uses obs_properties_add_button2 with its own private data.
        -- The callback return value means refresh properties, not editor success.
        obs.obs_property_button_clicked(b,nil)
    end
    if props then obs.obs_properties_destroy(props) end
    obs.obs_source_release(f)
    if ok then return true,"Permintaan membuka editor dikirim ke OBS." end
    return false,"Pilih DLL di filter VST. Jika sudah dipilih, periksa apakah editor sudah terbuka."
end

local function withMic(fn)
    local s=selected~="" and obs.obs_get_source_by_uuid(selected) or nil
    if not isMic(s) then
        if s then obs.obs_source_release(s) end
        status="Pilih sumber mic aktif di koleksi saat ini."
        return true
    end
    local result,ok,note=pcall(fn,s)
    obs.obs_source_release(s)
    status=result and note or "Operasi gagal. Lihat log skrip."
    if not result then obs.script_log(obs.LOG_WARNING,tostring(ok)) end
    return true
end
local function populate(props)
    local list=obs.obs_properties_get(props,"vst")
    obs.obs_property_list_clear(list)
    obs.obs_property_list_add_string(list,"Slot XM 05b (bawaan)","")
    local s=selected~="" and obs.obs_get_source_by_uuid(selected) or nil
    if isMic(s) then
        local filters=obs.obs_source_enum_filters(s)
        if filters then
            for _,f in ipairs(filters) do
                if obs.obs_source_get_unversioned_id(f)=="vst_filter" then
                    local name=obs.obs_source_get_name(f)
                    if name~=vstName then obs.obs_property_list_add_string(list,name,name) end
                end
            end
            obs.source_list_release(filters)
        end
    end
    if s then obs.obs_source_release(s) end
end
function script_description()
    return "XandMe | Filter asli OBS. Tidak membaca audio di Lua. Gunakan satu mic, tanpa Stereo Mix. Rantai hanya dapat dipasang pada sumber tanpa filter. Pilih DLL tepercaya di jendela Filter OBS."
end
function script_update(data)
    selected=obs.obs_data_get_string(data,"input")
    chosen=obs.obs_data_get_string(data,"vst")
    local method=obs.obs_data_get_string(data,"suppression")
    nativeOptions.suppression=method~="" and method or "rnnoise"
    nativeOptions.gate=obs.obs_data_get_bool(data,"gate")
    nativeOptions.upward=obs.obs_data_get_bool(data,"upward")
    nativeOptions.polarity=obs.obs_data_get_bool(data,"polarity")
end
function script_defaults(data)
    obs.obs_data_set_default_string(data,"suppression","rnnoise")
end
function script_properties()
    local p=obs.obs_properties_create()
    local list=obs.obs_properties_add_list(p,"input","Mikrofon",obs.OBS_COMBO_TYPE_LIST,obs.OBS_COMBO_FORMAT_STRING)
    obs.obs_property_list_add_string(list,"Pilih sumber mic","")
    local sources=obs.obs_enum_sources()
    if sources then
        for _,s in ipairs(sources) do
            if isMic(s) then obs.obs_property_list_add_string(list,obs.obs_source_get_name(s),obs.obs_source_get_uuid(s)) end
        end
        obs.source_list_release(sources)
    end
    local function button(id,title,fn)
        obs.obs_properties_add_button(p,id,title,function(props)
            withMic(fn)
            local label=obs.obs_properties_get(props,"result")
            if label then obs.obs_property_set_description(label,status) end
            populate(props)
            return true
        end)
    end
    local suppression=obs.obs_properties_add_list(p,"suppression","Noise suppression",obs.OBS_COMBO_TYPE_LIST,obs.OBS_COMBO_FORMAT_STRING)
    obs.obs_property_list_add_string(suppression,"RNNoise","rnnoise")
    obs.obs_property_list_add_string(suppression,"Speex","speex")
    obs.obs_property_list_add_string(suppression,"Tanpa suppression (vokal/nyanyian)","none")
    obs.obs_properties_add_bool(p,"gate","Noise gate (opsional)")
    obs.obs_properties_add_bool(p,"upward","Upward compressor (opsional)")
    obs.obs_properties_add_bool(p,"polarity","Invert polarity (opsional)")
    button("apply","Pasang rantai filter",function(s) return apply(s,false,nativeOptions) end)
    button("slot","Pasang rantai + VST 2.x",function(s) return apply(s,true,nativeOptions) end)
    button("manage","Buka Filter OBS",function(s)
        obs.obs_frontend_open_source_filters(s)
        return true,"Pilih filter untuk mengubah setelan atau urutannya."
    end)
    obs.obs_properties_add_list(p,"vst","Editor VST",obs.OBS_COMBO_TYPE_LIST,obs.OBS_COMBO_FORMAT_STRING)
    populate(p)
    obs.obs_property_set_modified_callback(list,function(props,prop,settings)
        selected=obs.obs_data_get_string(settings,"input")
        populate(props)
        return true
    end)
    button("open","Open Plugin Interface",editor)
    obs.obs_properties_add_text(p,"result",status,obs.OBS_TEXT_INFO)
    return p
end
-- Expose only for the isolated test runner. OBS ignores the returned value.
return {apply=apply, editor=editor, filters=spec, vstName=vstName}

