from typing import Any

from pymetkit.pymetkit import MarsRequest

from ._internal import Mars2Mars as _Mars2Mars
from ._internal import RequestValidity as RequestValidity
from ._internal import is_request_valid_for_conversion as _is_request_valid_for_conversion


def is_request_valid_for_conversion(mars_request: MarsRequest | dict[Any, Any]) -> RequestValidity:
    """
    Check that a pre-MTG2 MARS request describing one field can be converted.

    A request is not valid for conversion when the field it describes has no counterpart after the
    conversion, e.g. a statistic over a time window at step 0. `Mars2Mars.convert` raises for such a
    request, so call this first and skip the request when the result is falsy.

    :return: A `RequestValidity`: truthy when valid, otherwise `reason` says why not

    """
    if isinstance(mars_request, MarsRequest):
        return _is_request_valid_for_conversion(mars_request._internal)

    if isinstance(mars_request, dict):
        return _is_request_valid_for_conversion(mars_request)

    raise TypeError(f"Expected a MarsRequest or a dict, got {type(mars_request).__name__}")


class Mars2Mars:
    """
    Mars2Mars

    """

    def __init__(self, options: dict = {}):
        self._mars2mars = _Mars2Mars(options)

    def convert(self, mars_request: MarsRequest | dict[Any, Any]) -> tuple[dict[Any, Any], dict[Any, Any]]:
        """
        Convert a mars request

        Note:
        -----
        If you plan to encode the output of Mars2Mars' convert method, call it with a typed
        python dictionary, as the types are internally needed. Hand the result of that operation
        to this encode method (it currently doesn't support MarsRequests).

        :return: Tuple of misc and mars dictionary

        """
        if isinstance(mars_request, MarsRequest):
            return self._mars2mars.convert(mars_request._internal)

        if isinstance(mars_request, dict):
            return self._mars2mars.convert(mars_request)
