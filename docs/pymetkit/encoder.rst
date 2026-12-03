.. _PyMetkit_Encoder:

Encoders
========

``pymetkit.encoder`` provides the GRIB encoding step of the MARS pipeline:
:class:`~pymetkit.encoder.mars2grib.Mars2Grib` encodes field values as a GRIB2 message,
described by ``mars`` (and optionally ``misc``) dictionaries.

The encoder requires mars2grib to be included in the ``metkit`` build
(``ENABLE_MARS2GRIB``, see :ref:`installation-label`).

Mars2Grib
---------

.. autoapiclass:: pymetkit.encoder.mars2grib.Mars2Grib
   :members:

Encoding GRIB
-------------

:class:`~pymetkit.encoder.mars2grib.Mars2Grib.encode` takes the values and the dictionaries
describing them, and returns the encoded GRIB2 message as bytes:

.. code-block:: python

   from pymetkit.encoder.mars2grib import Mars2Grib

   mars = {
       "class": "od", "stream": "oper", "type": "fc", "expver": "0001",
       "origin": "ecmf", "grid": "N200", "param": 130, "levtype": "hl",
       "levelist": 2, "date": 20260205, "time": 0, "step": 0,
   }
   misc = {}

   values = [237.15] * 213988
   grib = Mars2Grib().encode(values, mars, misc)

The ``mars`` and ``misc`` dictionaries carry typed values that the encoder needs
internally. Passing a :class:`~pymetkit.MarsRequest` is not supported: it normalises all
values to strings, which the encoder rejects.
