define KernelPackage/usb3
  $(eval $(value KernelPackage/usb3))
  AUTOLOAD:=$(call AutoLoad,54,$(XHCI_AUTOLOAD),0)
endef

define KernelPackage/usb-xhci-hcd
  $(eval $(value KernelPackage/usb-xhci-hcd))
  AUTOLOAD:=$(call AutoLoad,54,xhci-hcd,0)
endef

