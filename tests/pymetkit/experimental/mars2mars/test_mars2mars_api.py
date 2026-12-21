import logging

import pytest

logger = logging.getLogger(__name__)

from pymetkit import MarsRequest, MarsSelection
from pymetkit.experimental.mars2mars import Mars2Mars, is_request_valid_for_conversion


def test_convert_mars_request_multi_value():

    mars_selection: MarsSelection = {
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "1",
        "date": "2026-02-09",
        "time": "00:00:00",
        "levtype": "sfc",
        "param": "261018/261019",
        "step": "0",
    }

    request = MarsRequest("retrieve", mars_selection).expand()

    with pytest.raises(RuntimeError, match="expects a single MARS point"):
        Mars2Mars().convert(mars_request=request)


def test_convert_mars_request_multi_value_dict():

    mars_selection: MarsSelection = {
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "1",
        "date": "2026-02-09",
        "time": "00:00:00",
        "levtype": "sfc",
        "param": ["261018", "261019"],
        "step": "0",
    }

    request = MarsRequest("retrieve", mars_selection).expand()

    with pytest.raises(RuntimeError, match="expects a single MARS point"):
        Mars2Mars().convert(mars_request=request)


def test_convert_mars_request_to_json():

    mars_selection: MarsSelection = {
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "1",
        "date": "2026-02-09",
        "time": "00:00:00",
        "levtype": "sfc",
        "param": "261018",
        "step": "0",
    }

    request = MarsRequest("retrieve", mars_selection).expand()

    [mars, misc] = Mars2Mars().convert(mars_request=request)

    import json

    logger.debug(json.dumps(mars))
    logger.debug(json.dumps(misc))


def test_convert_typed_dict_to_json():

    request = {
        "origin": "ecmf",
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "0001",
        "grid": "N200",
        "packing": "ccsds",
        "param": 130,
        "levtype": "hl",
        "levelist": 2,
        "date": 20260205,
        "time": 000000,
        "step": 0,
    }

    [request, misc] = Mars2Mars().convert(mars_request=request)

    import json

    logger.debug(json.dumps(request))
    logger.debug(json.dumps(misc))


def test_convert_typed_dict_multiple_values_to_json():

    request = {
        "origin": "ecmf",
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "0001",
        "grid": "N200",
        "packing": "ccsds",
        "param": [130, 131],
        "levtype": "hl",
        "levelist": 2,
        "date": 20260205,
        "time": 000000,
        "step": 0,
    }

    with pytest.raises(RuntimeError, match="is not of expected type"):
        Mars2Mars().convert(mars_request=request)


def test_convert_string_dict_to_json():

    request = {
        "origin": "ecmf",
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "0001",
        "grid": "N200",
        "packing": "ccsds",
        "param": "130",
        "levtype": "hl",
        "levelist": "2",
        "date": "20260205",
        "time": "000000",
        "step": "0",
    }

    with pytest.raises(RuntimeError, match="Key `param` is not of expected type `long` for dictionary"):
        [request, misc] = Mars2Mars().convert(mars_request=request)

        import json

        logger.debug(json.dumps(request))
        logger.debug(json.dumps(misc))


def test_flatten_convert_append_to_json(data_path):

    from pymetkit import parse_mars_request

    with (data_path / "mars2mars-test-requests.mars").open() as file:
        requests = parse_mars_request(file)

    assert len(requests) != 0, "Expected requests from request file"

    splitting_keys = [
        "class",
        "stream",
        "type",
        "expver",
        "levtype",
        "param",
        "levelist",
        "step",
        "date",
        "time",
        "number",
        "chem",
        "wavelength",
        "timespan",
        "hdate",
    ]

    mars2mars = Mars2Mars()

    convertedPoints = []

    for req in requests:
        expanded = req.expand()
        identifiers = expanded.split(splitting_keys)

        assert len(identifiers) != 0, "Expecting points not to be empty"

        logger.debug(f"Points: {identifiers[0:2]} ... {identifiers[-1]}")

        # A field without a counterpart after the conversion (e.g. a time window ending at step 0) is skipped
        valid = [identifier for identifier in identifiers if is_request_valid_for_conversion(identifier)]

        convertedPoints.extend([mars for [mars, _] in [mars2mars.convert(mars_request=point) for point in valid]])

    import json

    logger.debug(json.dumps(convertedPoints))


def _typed_point(param: int, step: int) -> dict:
    return {
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "0001",
        "date": 20260205,
        "time": 0,
        "levtype": "sfc",
        "param": param,
        "step": step,
    }


def _request_point(param: str, step: str) -> MarsRequest:
    mars_selection: MarsSelection = {
        "class": "od",
        "stream": "oper",
        "type": "fc",
        "expver": "1",
        "date": "2026-02-09",
        "time": "00:00:00",
        "levtype": "sfc",
        "param": param,
        "step": step,
    }
    return MarsRequest("retrieve", mars_selection).expand()


def test_is_request_valid_for_conversion_typed_dict():

    invalid = is_request_valid_for_conversion(_typed_point(228026, 0))
    assert not invalid
    assert not invalid.valid
    assert invalid.reason == "param=228026 is a statistic over a 3h window, and no window ends at step 0"

    valid = is_request_valid_for_conversion(_typed_point(228026, 6))
    assert valid
    assert valid.valid
    assert valid.reason == ""

    # Instantaneous fields keep step 0
    assert is_request_valid_for_conversion(_typed_point(167, 0))


def test_is_request_valid_for_conversion_mars_request():

    invalid = is_request_valid_for_conversion(_request_point("228026", "0"))
    assert not invalid
    assert "no window ends at step 0" in invalid.reason

    assert is_request_valid_for_conversion(_request_point("228026", "6"))
    assert is_request_valid_for_conversion(_request_point("167", "0"))


def test_convert_raises_for_request_not_valid_for_conversion():

    with pytest.raises(RuntimeError, match="not valid for conversion"):
        Mars2Mars().convert(mars_request=_typed_point(228026, 0))

    with pytest.raises(RuntimeError, match="not valid for conversion"):
        Mars2Mars().convert(mars_request=_request_point("228026", "0"))
