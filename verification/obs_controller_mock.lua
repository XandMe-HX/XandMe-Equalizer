-- Controller unit test only: no OBS audio processing or real plugins are loaded.
local missing, released = "", 0
obslua={
    obs_source_get_unversioned_id=function(s) return s.id end,
    obs_source_removed=function(s) return false end,
    obs_source_filter_count=function(s) return #s.filters end,
    obs_get_source_properties=function() return {} end,
    obs_properties_get=function() return {} end,
    obs_property_list_item_count=function() return 2 end,
    obs_property_list_item_string=function(_,i) return i==0 and "rnnoise" or "speex" end,
    obs_properties_destroy=function() end,
    obs_source_get_display_name=function(id) return id~=missing and id or nil end,
    obs_data_create_from_json=function(s) return s end,
    obs_source_create_private=function(id,name,settings) return {id=id,name=name,settings=settings} end,
    obs_data_release=function() end,
    obs_source_release=function() released=released+1 end,
    obs_source_filter_add=function(s,f) table.insert(s.filters,1,f) end,
    obs_source_filter_get_index=function(s,f)
        for i,v in ipairs(s.filters) do if v==f then return i-1 end end
        return -1
    end,
    obs_source_filter_remove=function(s,f)
        for i,v in ipairs(s.filters) do if v==f then table.remove(s.filters,i);return end end
    end
}
local ctl=dofile("obs/XandMe-OBS.lua")
local function mic() return {id="wasapi_input_capture",filters={}} end
local function chain(s)
    local out={}
    for i=#s.filters,1,-1 do table.insert(out,s.filters[i].id) end
    return table.concat(out,",")
end
local a=mic()
assert(ctl.apply(a,false))
assert(chain(a)=="gain_filter,noise_suppress_filter_v2,expander_filter,compressor_filter,basic_eq_filter,limiter_filter")
assert(not ctl.apply(a,true) and #a.filters==6)
local b=mic()
assert(ctl.apply(b,true,{suppression="none",gate=true,upward=true,polarity=true}))
assert(chain(b)=="gain_filter,noise_gate_filter,expander_filter,compressor_filter,basic_eq_filter,upward_compressor_filter,invert_polarity_filter,vst_filter,limiter_filter")
local c=mic()
assert(ctl.apply(c,false,{suppression="speex"}))
assert(c.filters[5].settings:find('"method":"speex"',1,true))
local d=mic();missing="upward_compressor_filter"
local before=released
assert(not ctl.apply(d,true,{suppression="none",upward=true}) and #d.filters==0 and released>before)
assert(not ctl.apply(d,false,{suppression="unknown"}) and #d.filters==0)
assert(not ctl.apply({id="wasapi_output_capture",filters={}},false))
print("PASS: native chain, no-overwrite, optional native stages, Speex, rollback, invalid mode, output capture rejection (mock only)")
