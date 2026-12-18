libs/LT2Compat/lt2_5: LithTech 2.5's header names, for AVP2

AVP2 was built against the LT 2.5 SDK with LT15_COMPAT defined, and includes
headers by names Jupiter does not ship. This directory supplies them. It goes
on an AVP2 module's include path after sdk/inc, as ../lt2 does, so a name
Jupiter has is always Jupiter's.

  * One-line forwarders (cpp_server_de.h, modellt.h, physics_lt.h, ...),
    each the same single #include as LT 2.5's SDK copy.
  * ltcompat.h: LT 2.5's table of 1.5-era names. Include it last.
  * ltsmartlink.h: LTSmartLink, rebuilt on Jupiter's LTObjRef.
  * lt2_5_message.h: ILTMessage's << and >>, as free functions on Jupiter's
    ILTMessage_Write and ILTMessage_Read, at LT 2.5's widths.

NOLF (LT 2.2) does not use this directory: it has no LT15_COMPAT names, and
its message code was converted to Jupiter's methods instead.
