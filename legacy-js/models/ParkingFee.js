// models/ParkingFee.js
import mongoose from 'mongoose';
const { Schema } = mongoose;

const ParkingFeeSchema = new Schema({
  county:      { type: String, required: true },
  location:    { type: String, required: true }, // e.g. “City Mall Lot A”
  vehicleReg:  { type: String, required: true },
  durationHrs: { type: Number, required: true },
  feeAmount:   { type: Number, required: true },
  paymentRef:  { type: String },
  paidAt:      { type: Date },
  status:      { type: String, enum: ['pending','paid'], default: 'pending' },
  createdBy:   { type: Schema.Types.ObjectId, ref: 'User', required: true },
}, { timestamps: true });

export default mongoose.models.ParkingFee 
  || mongoose.model('ParkingFee', ParkingFeeSchema);
