# VoxSurfer interface

Editable Figma design: https://www.figma.com/design/Zo2ZWn48g0HHSjabTqjNSF?node-id=2-32

The control surface retains the reference plugin's principal hierarchy: target at the top; vocal/music sensitivity and response at left; range and motorized rider at center; output at right; automation below. The treatment is an original VoxSurfer graphite design with mint accents, recessed channels and raised physical controls. It is a modern interpretation of the control arrangement, not an exact reproduction of Waves' artwork.

`tokens.json` specifies the 960 × 680 layout, Inter typography, colours, radii and reusable control dimensions. `figma-build.js` contains the actual editable Figma construction script. Controls use four local main components and 16 instances. Foundation colours, radii and spacing bind to Figma variables. Custom raised/recessed shadow styles supply the neumorphic treatment; panel shadows reuse the discovered Material 3 dark elevation style.

## Verification

Successful Figma readback: 193 descendants, including 66 editable text nodes and 16 component instances. All text explicitly uses Inter. No image fills or flattened UI screenshots exist in the design.

The subsequent Figma screenshot request failed because the connected Starter plan reached its MCP tool quota. The design therefore has structural and font validation, but has not received the required exported-image visual check. Review the Figma frame for text clipping and overlaps before treating it as a production visual specification. No Figma AI generation credits were used.

## Native rendering

Use an embedded Inter font for exact typography, subject to its font licence. Native system fallback will vary between macOS and Windows. Faders and knobs should be drawn at the current editor scale, with parameter hit regions and keyboard support independent of the decorative face. The Figma controls show representative static values; live metering and motor movement belong to the processor/editor implementation.

## Logo and resize update

The native plugin embeds the user-supplied `Assets/VoxSurfer-logo.png` at the top left, preserving its alpha and aspect ratio. The complete control canvas scales proportionally from 720×510 to 1920×1360 using the lower-right resize handle or a supporting host. Editor width is recalled in session state. Small/default/large native render checks pass. The Figma canvas predates this logo/resize addition; its connected plan quota still blocks further canvas edits.
