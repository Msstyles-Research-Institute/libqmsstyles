# msstyles documentation

Most information here has been taken from [msstyleEditor's wiki](https://github.com/nptr/msstyleEditor/wiki/.msstyles-Format). 
This is also unfinished.

## Resource information

### CMAP

Class map.

Each letter is separated by one null byte, while the names themselves are separated from each other by at least two null bytes.

### BCMAP

Base class map.

This resource contains class inheritance information. The first 4 bytes are the amount of parent indexes. The data that follows is an `uint32` array. The indices here are offset by the `globals` class' own index.

### MINCOLORDEPTH

Pretty self explanatory.

### STBL

Symbol table?

Contains the enumeration values, property IDs, and the names for each state and part IDs in a class.

Only Longhorn (pre-reset and post-reset) seem to have this resource.

### VARIANT_*X*

Visual style variant.

Contains the properties for each state and part.

The first 32 bytes is the property header, which contains important information about the property. The rest is the property data itself. Each property is separated by 4 null bytes. 

The following table shows the offset, size and description of each section in the header.

| Offset | Size | Description |
|--------|------|-------------|
| 0 | 4 | Contains the ID of the name. |
| 4 | 4 | Contains the ID of the type. |
| 8 | 4 | Contains the ID of the class it's part of. |
| 12 | 4 | Contains the ID of the part it's part of. |
| 16 | 4 | Contains the ID of the state it's part of. |
| 20 | 4 | Contains the ID of the PE binary resource this property will utilize. Data size should be ignored if this is set. |
| 24 | 4 | Reserved. Seems to always be null. |
| 28 | 4 | Contains the size of the data that follows this header. |
 

### VMAP

Variants map.

Stores the name of every variant available in the visual style. 

The first 4 bytes indicate the size of the string that follows. The next string is spaced out by a minimum of 4 bytes. Each string will always have its size as 4 bytes before it.

### RMAP

Root map.

Contains visual style metadata such as name, display name, description, company, author, etc.

In `aero.msstyles`, only name and last updated date are set. Name and tooltip also repeat twice in that order specifically after last updated date (could it be that RMAP also stores the metadata for each variant?).

### PACKTHEM_VERSION

The version of the official Microsoft msstyles packaging tool used to package the msstyles file.

This can be used to determine the format of the msstyles data.

XP's version is 0x0300 (3). Longhorn and later's version is 0x0400 (4).

### AMAP

TODO

### STREAM/BLOB

A resource containing miscellaneous data that isn't necessarily images.

In Longhorn builds, this resource contains stuff like DirectX mesh data (D3DXSTREAM), BAML data (BAMLSTREAM) and PNG data (PNGSTREAM).

In Vista and later, it only seems to contain DWMWindow's ATLASIMAGE.

## Structure

The visual style structure is as follows:

- globals (Common Properties inherits other properties from here)
- Base class (this one will be the fallback for when the class doesn't have properties in a requested state/in the common state)
- Class (example: `Button`)
	- Common Properties (parts inherit props from here)
	- Part (example: `Push Button`)
		- Common (states inherit props from here) 
		- State (example: `Normal`)
			- Property

## Properties

Explains some special properties and their behavior.

### TRANSITIONDURATIONS

An integer list containing the durations for each state (except state 1) transition.

The first number in this list sets the total count of number in it. The second number sets how many durations there are per-group. The third number is a separator. This same number separates each group from eachother.

A group represents one of the states. It is in descending order. (so, state 1, state 2, and so on). The size of a group is set by the duration count per-group found earlier. The first number in a group sets the duration for when the control enters the state it represents, the last number sets the duration for when the control leaves the state it represents. The purpose of durations inbetween the first and the last is unknown at the moment. They might also serve a different purpose depending on the control.

Not all states treat their durations the same way, though. For example, `Button.PushButton(Defaulted Animating)`'s enter duration is used as the speed that the control switches between its default animating state and its default idle state.
