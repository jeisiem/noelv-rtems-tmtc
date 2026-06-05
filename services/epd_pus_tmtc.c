#include "services/ccsds_pus_format.h"
#include "services/epd_pus_mission.h"
#include "services/epd_pus_tmtc.h"
#include "services/serialize.h"

void epd_pus_build_tm_1_1
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x07;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 1;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_1_2_crc_error
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl,
	uint16_t tc_packet_err_ctrl,
	uint16_t crc_value
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x0D;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 2;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);
	serialize_uint16(0x0002, &p_tm_descriptor->p_tm_bytes[14]);
	serialize_uint16(tc_packet_err_ctrl, &p_tm_descriptor->p_tm_bytes[16]);
	serialize_uint16(crc_value, &p_tm_descriptor->p_tm_bytes[18]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_1_2_illegal_type
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x09;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 2;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);
	serialize_uint16(0x0003, &p_tm_descriptor->p_tm_bytes[14]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_1_2_illegal_subtype
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x09;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 2;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);
	serialize_uint16(0x0004, &p_tm_descriptor->p_tm_bytes[14]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_1_7
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x07;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 7;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_1_8
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint16_t tc_packet_id,
	uint16_t tc_packet_seq_ctrl
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x07;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 1;
	df_header.subtype = 8;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	serialize_uint16(tc_packet_id, &p_tm_descriptor->p_tm_bytes[10]);
	serialize_uint16(tc_packet_seq_ctrl, &p_tm_descriptor->p_tm_bytes[12]);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_17_2(tm_descriptor_t * p_tm_descriptor,
		uint16_t tm_seq_counter)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	tm_packet_header.packet_length = 0x03;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 17;
	df_header.subtype = 2;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}

void epd_pus_build_tm_3_25_sid0
(
	tm_descriptor_t * p_tm_descriptor,
	uint16_t tm_seq_counter,
	uint8_t * hk_parameter,
	uint32_t num_params
)
{
	struct ccsds_pus_tmtc_packet_header tm_packet_header;
	struct ccsds_pus_tm_df_header df_header;

	tm_packet_header.packet_id = ccsds_pus_tm_build_packet_id(EPD_APID);

	tm_packet_header.packet_seq_ctrl =
		ccsds_pus_tm_build_packet_seq_ctrl(0x3, tm_seq_counter);

	/*
	 * The source data field contains one byte for the SID and num_params
	 * bytes for the housekeeping parameters.
	 */
	tm_packet_header.packet_length = 4 + 1 + num_params - 1;

	df_header.version = ccsds_pus_tm_build_df_header_version(0x1);
	df_header.type = 3;
	df_header.subtype = 25;
	df_header.destinationID = EPD_DESTINATION_ID;

	ccsds_pus_tm_set_fields(&p_tm_descriptor->p_tm_bytes[0], &tm_packet_header,
			&df_header);

	p_tm_descriptor->p_tm_bytes[10] = 0;

	for (uint32_t i = 0; i < num_params; i = i + 1)
	{
		p_tm_descriptor->p_tm_bytes[11 + i] = hk_parameter[i];
	}

	// Store the total number of serialized telemetry bytes.
	p_tm_descriptor->tm_num_bytes = 6 + tm_packet_header.packet_length + 1;

	return;
}
