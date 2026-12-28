$(eval $(call gb_Library_Library,vclplug_purpleos))

$(eval $(call gb_Library_use_sdk_api,vclplug_purpleos))

$(eval $(call gb_Library_set_include,vclplug_purpleos,\
	$$(INCLUDE) \
	-I$(SRCDIR)/vcl/inc \
	-I$(SRCDIR)/vcl/purpleos \
))

$(eval $(call gb_Library_use_externals,vclplug_purpleos,\
	cairo \
	freetype \
	harfbuzz \
	fontconfig \
))

$(eval $(call gb_Library_use_libraries,vclplug_purpleos,\
	vcl \
	tl \
	sal \
	cppu \
	comphelper \
))

$(eval $(call gb_Library_add_exception_objects,vclplug_purpleos,\
	vcl/purpleos/purpleos_appbar \
	vcl/purpleos/purpleos_bridge \
	vcl/purpleos/purpleos_compositor \
	vcl/purpleos/purpleos_clipboard \
	vcl/purpleos/purpleos_fonts \
	vcl/purpleos/purpleos_input \
	vcl/purpleos/purpleos_menu \
	vcl/purpleos/purpleos_profile \
	vcl/purpleos/purpleos_inst \
))
