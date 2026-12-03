import logging
import warnings
from typing import Any, overload

from pymetkit.pymetkit_type import MarsRequest

from ._internal import Mars2Grib as _Mars2Grib

logger = logging.getLogger(__name__)


class Mars2Grib:
    """Encode field values as a GRIB2 message, described by ``mars`` and optionally ``misc`` dictionaries."""

    def __init__(self, options: dict | None = None):
        self._mars2grib = _Mars2Grib() if options is None else _Mars2Grib(options)

    @overload
    def encode(self, values: list[float], mars: MarsRequest, misc: MarsRequest | None = None) -> bytes: ...
    @overload
    def encode(self, values: list[float], mars: dict[Any, Any], misc: dict[Any, Any] | None = None) -> bytes: ...

    def encode(self, values: list[float], mars, misc=None) -> bytes:
        """Encode values as a GRIB2 message, described by *mars* and optionally *misc*.

        Parameters
        ----------
        values:
            Values to encode.
        mars:
            Mars keys describing the values.
        misc:
            Miscellaneous (non-mars) keys describing the values. Optional, defaults to empty.

        Returns
        -------
        bytes
            Encoded GRIB2 message.

        Notes
        -----
        To encode the output of ``Mars2Mars``, call its ``convert`` method with a typed
        python dictionary, as the types are needed internally, and hand the result to
        this method (it does not support ``MarsRequest``).
        """
        if isinstance(mars, MarsRequest) and (isinstance(misc, MarsRequest) or misc is None):
            # mars_internal = mars._internal
            # misc_internal = MarsRequest("retrieve", {})._internal if misc is None else misc._internal
            # return self._mars2grib.encode(values, mars_internal, misc_internal)
            raise ValueError("Mars2Grib::encode: Currently metkit::mars::MarsRequest is not supported.")
        elif isinstance(mars, dict) and (isinstance(misc, dict) or misc is None):
            misc_internal = {} if misc is None else misc
            try:
                return self._mars2grib.encode(values, mars, misc_internal)
            except RuntimeError:
                warnings.warn(
                    "Mars2Grib::encode: Encountered an issue with the type found in the dictionary. "
                    "If you handed in the result of Mars2Mars, make sure to call that function with a typed python dict. "
                    "Hand the result to the encode method, afterwards.",
                    stacklevel=2,
                )
                raise
        else:
            raise ValueError("Mars2Grib:encode:: mars and misc have to be the same object type: MarsRequest or dict")
