.. _PyMetkit_Encoder:

Encoder
=======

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
       "grid": "N200", "param": 167, "levtype": "sfc",
       "date": 20260205, "time": 0, "step": 0,
   }
   misc = {"generatingProcessIdentifier": 2}  # 2 = CY50r2 in the new component scheme

   values = [237.15] * 213988
   grib = Mars2Grib().encode(values, mars, misc)

The ``mars`` and ``misc`` dictionaries carry typed values that the encoder needs
internally. ``misc`` is optional and defaults to empty. Passing a
:class:`~pymetkit.MarsRequest` is not supported: it normalises all values to strings,
which the encoder rejects.

Here the request describes 2 m temperature: ecCodes reads it back as param 167 (``2t``)
on ``levtype`` sfc.
